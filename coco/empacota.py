#!/usr/bin/env python3
# Empacota o ATAC-C para o TRS-80 Color Computer a partir do .hex do asm80:
#
#   ATACC.BIN  binario do Disk BASIC (LOADM"ATACC":EXEC)
#   atacc.dsk  disquete de 35 trilhas com o ATACC.BIN
#   atacc.cas  fita para o CLOADM (CLOADM:EXEC)
#   atacc.wav  a mesma fita em audio, para gravar ou tocar na entrada de cassete
#
# Uso: python3 empacota.py atacc.hex
import math
import re
import struct
import sys
import wave


def le_hex(caminho):
    mem = {}
    for linha in open(caminho):
        linha = linha.strip()
        if not linha.startswith(":"):
            continue
        n, end, tipo = int(linha[1:3], 16), int(linha[3:7], 16), int(linha[7:9], 16)
        if tipo == 0:
            for i, b in enumerate(bytes.fromhex(linha[9:9 + 2 * n])):
                mem[end + i] = b
    ini, fim = min(mem), max(mem) + 1
    return ini, bytes(mem.get(a, 0) for a in range(ini, fim))


def entrada(lst, padrao):
    m = re.search(r"^INICIO:\s+([0-9A-F]{4})", open(lst).read(), re.M)
    return int(m.group(1), 16) if m else padrao


def faz_bin(carga, dados, exec_):
    return (bytes([0x00]) + struct.pack(">HH", len(dados), carga) + dados
            + bytes([0xFF, 0x00, 0x00]) + struct.pack(">H", exec_))


def faz_dsk(nome, ext, conteudo):
    disco = bytearray([0xFF] * (35 * 18 * 256))

    def setor(trilha, s):               # s de 1 a 18
        return (trilha * 18 + s - 1) * 256

    granulos = [g for g in range(68)]
    usados = []
    pos = 0
    while pos < len(conteudo):
        g = granulos.pop(0)
        trilha = g // 2 + (1 if g >= 34 else 0)
        s0 = 1 + (g % 2) * 9
        pedaco = conteudo[pos:pos + 9 * 256]
        for k in range(0, len(pedaco), 256):
            a = setor(trilha, s0 + k // 256)
            bloco = pedaco[k:k + 256]
            disco[a:a + len(bloco)] = bloco
        usados.append((g, (len(pedaco) + 255) // 256))
        pos += 9 * 256
    fat = bytearray([0xFF] * 256)
    for i, (g, setores) in enumerate(usados):
        fat[g] = usados[i + 1][0] if i + 1 < len(usados) else 0xC0 + setores
    a = setor(17, 2)
    disco[a:a + 256] = fat
    ultimo = len(conteudo) % 256 or 256
    ent = (nome.ljust(8).encode() + ext.ljust(3).encode() + bytes([0x02, 0x00, usados[0][0]])
           + struct.pack(">H", ultimo) + bytes(16))
    a = setor(17, 3)
    disco[a:a + 32] = ent
    for s in range(3, 12):              # resto do diretorio: entradas nunca usadas
        a = setor(17, s)
        if s == 3:
            disco[a + 32:a + 256] = bytes([0xFF] * 224)
        else:
            disco[a:a + 256] = bytes([0xFF] * 256)
    return bytes(disco)


def bloco_cas(tipo, dados):
    soma = (tipo + len(dados) + sum(dados)) & 0xFF
    return bytes([0x55, 0x3C, tipo, len(dados)]) + dados + bytes([soma, 0x55])


def faz_cas(nome, carga, exec_, dados):
    lider = bytes([0x55] * 128)
    cab = nome.ljust(8).encode() + bytes([0x02, 0x00, 0x00]) + struct.pack(">HH", exec_, carga)
    cas = lider + bloco_cas(0x00, cab) + lider
    for i in range(0, len(dados), 255):
        cas += bloco_cas(0x01, dados[i:i + 255])
    cas += bloco_cas(0xFF, b"")
    return cas


def faz_wav(caminho, cas, nome_bloco_fim):
    taxa = 22050
    amostras = bytearray()

    def ciclo(freq):
        n = round(taxa / freq)
        for i in range(n):
            amostras.append(128 + int(100 * math.sin(2 * math.pi * i / n)))

    def silencio(seg):
        amostras.extend(bytes([128] * int(taxa * seg)))

    silencio(0.5)
    for i, b in enumerate(cas):
        if i == nome_bloco_fim:
            silencio(0.5)               # o CoCo para o motor depois do cabecalho
        for bit in range(8):
            ciclo(2400 if (b >> bit) & 1 else 1200)
    silencio(0.5)
    with wave.open(caminho, "wb") as w:
        w.setnchannels(1)
        w.setsampwidth(1)
        w.setframerate(taxa)
        w.writeframes(bytes(amostras))


def main():
    carga, dados = le_hex(sys.argv[1])
    exec_ = entrada(sys.argv[1].replace(".hex", ".lst"), carga)
    binario = faz_bin(carga, dados, exec_)
    open("ATACC.BIN", "wb").write(binario)
    open("atacc.dsk", "wb").write(faz_dsk("ATACC", "BIN", binario))
    cas = faz_cas("ATACC", carga, exec_, dados)
    open("atacc.cas", "wb").write(cas)
    faz_wav("atacc.wav", cas, 128 + 4 + 15 + 2)
    print(f"carga ${carga:04X}, fim ${carga + len(dados) - 1:04X}, exec ${exec_:04X}, "
          f"{len(dados)} bytes")


if __name__ == "__main__":
    main()
