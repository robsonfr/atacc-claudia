#!/usr/bin/env python3
"""
Emulador minimo de ZX Spectrum para testar o ATAC-C sem tela.

Usa o nucleo Z80 do pacote "z80" (pip install z80) e emula so o que o jogo
usa: 64 KB de RAM, teclado (porta FEh), Kempston sem botoes (porta 1Fh),
interrupcao de 50 Hz e a tela (bitmap + atributos). O codigo e carregado
direto do .ihx em 0x8000, sem a ROM; o AY e ignorado.
Para o teste "de verdade" (fita, ROM do 128, AY) foi usado o Fuse.

Uso: zx_emu.py atacc.ihx atacc.noi roteiro.txt saida/

Roteiro (tempo em segundos):
    5.0  tecla ENTER 0.15     (aperta por 0.15 s; tambem 1, 2, A..Z, ESPACO, CAPS, SYM)
    6.0  digita XYZ
    7.0  tela nome            (grava saida/nome.png)
    8.0  segura CAPS / solta CAPS
    9.0  piloto on|off        (move a nave ate o inimigo com O/P e atira com ESPACO)
    9.5  poke 0xC010 0x00 / peek 0xC010
    60   fim
"""
import os
import sys

import z80
from PIL import Image

TICKS_QUADRO = 70908                    # Spectrum 128: 3,5469 MHz / 50 Hz
LINHAS = ["CAPS Z X C V", "A S D F G", "Q W E R T", "1 2 3 4 5",
          "0 9 8 7 6", "P O I U Y", "ENTER L K J H", "ESPACO SYM M N B"]
TECLAS = {}
for r, l in enumerate(LINHAS):
    for b, k in enumerate(l.split()):
        TECLAS[k] = (r, b)
TECLAS[" "] = TECLAS["ESPACO"]
CORES = [(0, 0, 0), (0, 0, 0xD7), (0xD7, 0, 0), (0xD7, 0, 0xD7), (0, 0xD7, 0), (0, 0xD7, 0xD7), (0xD7, 0xD7, 0), (0xD7, 0xD7, 0xD7)]
BRILHO = [(0, 0, 0), (0, 0, 0xFF), (0xFF, 0, 0), (0xFF, 0, 0xFF), (0, 0xFF, 0), (0, 0xFF, 0xFF), (0xFF, 0xFF, 0), (0xFF, 0xFF, 0xFF)]


class Spectrum:
    def __init__(self):
        self.m = z80.Z80Machine()
        self.apertadas = set()
        self.m.set_input_callback(self.entrada)
        self.m.set_output_callback(lambda porta, valor: None)
        self.m.set_get_int_vector_callback(lambda: 0xFF)
        self.quadros = 0

    def entrada(self, porta):
        if porta & 0xFF == 0x1F:
            return 0                        # Kempston sem nada apertado
        if porta & 1 == 0:                  # ULA: teclado
            alto = porta >> 8
            v = 0x1F
            for (r, b) in self.apertadas:
                if not (alto >> r) & 1:
                    v &= ~(1 << b)
            return v | 0xA0
        return 0xFF

    def carrega_ihx(self, caminho):
        mem = self.m.memory
        for l in open(caminho):
            l = l.strip()
            if l.startswith(":") and int(l[7:9], 16) == 0:
                n, end = int(l[1:3], 16), int(l[3:7], 16)
                for i, b in enumerate(bytes.fromhex(l[9:9 + 2 * n])):
                    mem[end + i] = b

    def quadro(self):
        self.m.ticks_to_stop = TICKS_QUADRO
        self.m.run()
        self.m.on_handle_active_int()
        self.quadros += 1

    def tela(self, caminho):
        mem = self.m.memory
        im = Image.new("RGB", (256, 192))
        px = im.load()
        for y in range(192):
            base = 0x4000 | ((y & 0xC0) << 5) | ((y & 7) << 8) | ((y & 0x38) << 2)
            for cx in range(32):
                b = mem[base + cx]
                a = mem[0x5800 + (y >> 3) * 32 + cx]
                pal = BRILHO if a & 0x40 else CORES
                tinta, papel = pal[a & 7], pal[(a >> 3) & 7]
                for k in range(8):
                    px[cx * 8 + k, y] = tinta if b & (0x80 >> k) else papel
        im.resize((512, 384), Image.NEAREST).save(caminho)

    def palavra(self, end):
        v = self.m.memory[end] | (self.m.memory[end + 1] << 8)
        return v - 65536 if v >= 32768 else v


def main():
    ihx, noi, roteiro, saida = sys.argv[1:5]
    os.makedirs(saida, exist_ok=True)
    simb = {}
    for l in open(noi):
        p = l.split()
        if len(p) == 3 and p[0] == "DEF":
            simb[p[1]] = int(p[2], 16)
    z = Spectrum()
    z.carrega_ihx(ihx)
    z.m.pc = 0x8000
    z.m.sp = 0xFDF0
    eventos = []
    for l in open(roteiro):
        l = l.split("#")[0].split()
        if l:
            eventos.append((float(l[0]), l[1], l[2:]))
    eventos.sort(key=lambda e: e[0])
    soltar, piloto = [], False
    fim = eventos[-1][0]
    while z.quadros / 50 < fim:
        t = z.quadros / 50
        while eventos and eventos[0][0] <= t:
            _, acao, args = eventos.pop(0)
            if acao == "tecla":
                z.apertadas.add(TECLAS[args[0]])
                soltar.append((t + float(args[1] if len(args) > 1 else 0.15), TECLAS[args[0]]))
            elif acao == "segura":
                z.apertadas.add(TECLAS[args[0]])
            elif acao == "solta":
                z.apertadas.discard(TECLAS[args[0]])
            elif acao == "digita":
                for i, ch in enumerate(args[0]):
                    eventos.append((t + 0.3 * i, "tecla", [ch.upper(), "0.12"]))
                eventos.sort(key=lambda e: e[0])
            elif acao == "tela":
                z.tela(os.path.join(saida, args[0] + ".png"))
            elif acao == "piloto":
                piloto = args[0] == "on"
                for k in ("O", "P", "ESPACO"):
                    z.apertadas.discard(TECLAS[k])
            elif acao == "poke":
                z.m.memory[int(args[0], 0)] = int(args[1], 0)
            elif acao == "peek":
                print(f"t={t:.2f} [{args[0]}] = {z.m.memory[int(args[0], 0)]:02X}")
        for s in list(soltar):
            if s[0] <= t:
                z.apertadas.discard(s[1])
                soltar.remove(s)
        if piloto:
            nx, ex = z.palavra(simb["_ship_x"]), z.palavra(simb["_enemy_x"])
            for k in ("O", "P", "ESPACO"):
                z.apertadas.discard(TECLAS[k])
            if nx < ex - 1:
                z.apertadas.add(TECLAS["P"])
            elif nx > ex + 1:
                z.apertadas.add(TECLAS["O"])
            else:
                z.apertadas.add(TECLAS["ESPACO"])
        z.quadro()
    print(f"fim t={z.quadros / 50:.1f} PC={z.m.pc:04X}")


if __name__ == "__main__":
    main()
