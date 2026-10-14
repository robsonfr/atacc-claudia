#!/usr/bin/env python3
"""
Emulador minimo de TRS-80 Color Computer 1/2 para testar o ATAC-C.

Usa a CPU 6809 do pacote MC6809 (pip install MC6809) e emula so o que o
jogo usa: 32 KB de RAM, PIA0 (teclado e sincronismo de quadro), PIA1 (DAC e
modo do VDG), SAM (endereco da tela) e o VDG em PMODE 4. Nao precisa das
ROMs da Tandy: o .BIN e carregado direto na memoria, como faria o LOADM.

Uso:
    coco_emu.py ATACC.BIN roteiro.txt saida/

O roteiro tem uma acao por linha, com o tempo em segundos emulados:
    5.0  tecla ESPACO 0.1     (aperta por 0.1 s)
    6.0  digita 2
    7.0  tela nome            (salva saida/nome.png)
    8.0  segura DIREITA       (ate um "solta")
    9.0  solta DIREITA
    9.5  piloto on|off        (move a nave ate o inimigo e atira)
    9.6  poke 0x0040 0x13
    60   fim
"""
import os
import sys

from MC6809.components.cpu6809 import CPU
from MC6809.components.memory import Memory
from MC6809.core.configs import BaseConfig
from PIL import Image

CLOCK = 894886
CICLOS_QUADRO = 14934           # 262 linhas x 57 ciclos (NTSC/PAL-M)

# matriz do teclado: (coluna, linha)
TECLAS = {}
for i, c in enumerate("@ABCDEFGHIJKLMNOPQRSTUVWXYZ"):
    TECLAS[c] = (i % 8, i // 8)
for i, c in enumerate("01234567"):
    TECLAS[c] = (i, 4)
for i, c in enumerate("89:;,-./"):
    TECLAS[c] = (i, 5)
TECLAS.update({"CIMA": (3, 3), "BAIXO": (4, 3), "ESQUERDA": (5, 3), "DIREITA": (6, 3),
               "ESPACO": (7, 3), " ": (7, 3), "ENTER": (0, 6), "CLEAR": (1, 6),
               "BREAK": (2, 6), "SHIFT": (7, 6)})


class MemoriaSemCiclos(Memory):
    """O MC6809 soma 1 ciclo a cada acesso a memoria, alem dos ciclos da
    instrucao; aqui esse extra e desfeito para o tempo ficar correto."""

    def read_byte(self, address):
        v = super().read_byte(address)
        self.cpu.cycles -= 1
        return v

    def write_byte(self, address, value):
        r = super().write_byte(address, value)
        self.cpu.cycles -= 1
        return r


class Config(BaseConfig):
    RAM_START = 0x0000
    RAM_END = 0x7FFF
    ROM_START = 0x8000
    ROM_END = 0xFFFF


class CoCo:
    def __init__(self):
        cfg = Config({"verbosity": None, "trace": None})
        self.mem = MemoriaSemCiclos(cfg)
        self.cpu = CPU(self.mem, cfg)
        self.ram = bytearray(0x10000)
        self.apertadas = set()
        self.ff02 = 0xFF
        self.flag_quadro = 0
        self.ff22 = 0
        self.sam = 0
        self.dac = []
        self.prox_quadro = CICLOS_QUADRO
        self.hist = []
        self.codigo = (0, 0x10000)
        self.mem.add_read_byte_callback(self.le_io, 0xFF00, 0xFFFF)
        self.mem.add_write_byte_callback(self.escreve_io, 0xFF00, 0xFFFF)

    # ---- E/S
    def le_io(self, ciclos, ultimo, end):
        if end == 0xFF00 or end == 0xFF04 or end == 0xFF08 or end == 0xFF0C:
            linhas = 0x7F
            for (col, lin) in self.apertadas:
                if not (self.ff02 >> col) & 1:
                    linhas &= ~(1 << lin)
            return linhas | 0x80
        if end == 0xFF02:
            self.flag_quadro = 0
            return self.ff02
        if end == 0xFF03:
            return 0x37 | (0x80 if self.flag_quadro else 0)
        if end == 0xFF01:
            return 0x34
        if end == 0xFF22:
            return self.ff22
        return 0xFF

    def escreve_io(self, ciclos, ultimo, end, valor):
        if end == 0xFF02:
            self.ff02 = valor
        elif end == 0xFF20:
            self.dac.append((self.cpu.cycles, valor >> 2))
        elif end == 0xFF22:
            self.ff22 = valor
        elif 0xFFC0 <= end <= 0xFFDF:
            bit = (end - 0xFFC0) >> 1
            if end & 1:
                self.sam |= 1 << bit
            else:
                self.sam &= ~(1 << bit)

    # ---- carga
    def carrega_bin(self, caminho):
        d = open(caminho, "rb").read()
        i = 0
        while True:
            tipo = d[i]
            n = (d[i + 1] << 8) | d[i + 2]
            end = (d[i + 3] << 8) | d[i + 4]
            if tipo == 0xFF:
                return end
            self.mem.load(end, d[i + 5:i + 5 + n])
            self.codigo = (end, end + n)
            i += 5 + n

    # ---- video
    def tela(self, caminho, escala=2):
        base = ((self.sam >> 3) & 0x7F) * 512
        css = (self.ff22 >> 3) & 1
        aceso = (240, 240, 200) if css else (60, 220, 60)
        im = Image.new("RGB", (256, 192))
        px = im.load()
        for y in range(192):
            for xb in range(32):
                b = self.mem.read_byte(base + y * 32 + xb)
                for k in range(8):
                    if b & (0x80 >> k):
                        px[xb * 8 + k, y] = aceso
        im = im.resize((256 * escala, 192 * escala), Image.NEAREST)
        borda = Image.new("RGB", (im.width + 32, im.height + 32), (0, 0, 0))
        borda.paste(im, (16, 16))
        borda.save(caminho)

    # ---- execucao
    def roda_ate(self, ciclo_alvo):
        cpu = self.cpu
        hist = self.hist
        while cpu.cycles < ciclo_alvo:
            pc = cpu.program_counter.value
            hist.append(pc)
            if len(hist) > 64:
                del hist[0]
            if not (self.codigo[0] <= pc < self.codigo[1]):
                raise RuntimeError("PC fora do programa: " + " ".join(f"{a:04X}" for a in hist))
            cpu.get_and_call_next_op()
            if cpu.cycles >= self.prox_quadro:
                self.prox_quadro += CICLOS_QUADRO
                self.flag_quadro = 1


def main():
    binario, roteiro, saida = sys.argv[1:4]
    os.makedirs(saida, exist_ok=True)
    m = CoCo()
    m.cpu.program_counter.set(m.carrega_bin(binario))
    m.cpu.system_stack_pointer.set(0x7F00)
    eventos = []
    for linha in open(roteiro):
        linha = linha.split("#")[0].split()
        if linha:
            eventos.append((float(linha[0]), linha[1:]))
    eventos.sort(key=lambda e: e[0])
    soltar = []
    piloto = False
    simbolos = {}
    if len(sys.argv) > 4:
        for l in open(sys.argv[4]):
            p = l.split()
            if len(p) >= 2:
                simbolos[p[0].upper()] = int(p[1], 16)
    t = 0.0
    passo = 0.02
    fim = eventos[-1][0] if eventos else 10
    while t < fim + 1e-9:
        for ev in [e for e in eventos if abs(e[0] - t) < passo / 2]:
            acao, args = ev[1][0], ev[1][1:]
            if acao == "tecla":
                m.apertadas.add(TECLAS[args[0]])
                soltar.append((t + float(args[1]), TECLAS[args[0]]))
            elif acao == "segura":
                m.apertadas.add(TECLAS[args[0]])
            elif acao == "solta":
                m.apertadas.discard(TECLAS[args[0]])
            elif acao == "digita":
                for k, ch in enumerate(" ".join(args)):
                    soltar.append((t + 0.15 * k, None, TECLAS[ch.upper()]))
                    soltar.append((t + 0.15 * k + 0.08, TECLAS[ch.upper()]))
            elif acao == "tela":
                m.tela(os.path.join(saida, args[0] + ".png"))
            elif acao == "piloto":
                piloto = args[0] == "on"
                if not piloto:
                    for k in ("ESQUERDA", "DIREITA", "ESPACO"):
                        m.apertadas.discard(TECLAS[k])
            elif acao == "poke":
                m.mem.write_byte(int(args[0], 0), int(args[1], 0))
            elif acao == "peek":
                print(f"t={t:.2f} [{args[0]}] = {m.mem.read_byte(int(args[0], 0)):02X}")
            elif acao == "pc":
                print(f"t={t:.2f} PC={m.cpu.program_counter.value:04X}")
        for s in list(soltar):
            if s[0] <= t + 1e-9:
                if len(s) == 3:
                    m.apertadas.add(s[2])
                else:
                    m.apertadas.discard(s[1])
                soltar.remove(s)
        if piloto:
            nx = m.mem.read_byte(simbolos["NAVE_X"])
            ex = m.mem.read_byte(simbolos["INIMIGO_X"])
            for k in ("ESQUERDA", "DIREITA", "ESPACO"):
                m.apertadas.discard(TECLAS[k])
            if nx < ex - 1:
                m.apertadas.add(TECLAS["DIREITA"])
            elif nx > ex + 1:
                m.apertadas.add(TECLAS["ESQUERDA"])
            else:
                m.apertadas.add(TECLAS["ESPACO"])
        m.roda_ate(int((t + passo) * CLOCK))
        t += passo
    print(f"fim t={t:.2f} PC={m.cpu.program_counter.value:04X} ciclos={m.cpu.cycles}")


if __name__ == "__main__":
    main()
