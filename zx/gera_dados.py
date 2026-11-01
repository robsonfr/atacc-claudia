#!/usr/bin/env python3
# Gera zx/dados.h: sprites, fonte e tabelas do ATAC-C para ZX Spectrum.
#
# - Sprites: os 5 desenhos de original/ATAC-C.BMP viram monocromaticos
#   (acesos os pixels de cor 1 e 3, como no port de CoCo) e sao gravados ja
#   deslocados nas 8 posicoes de bit, 16 linhas x 3 bytes, para o desenho em
#   XOR ser rapido. A cor vem dos atributos (verde, vermelho, amarelo).
# - Fonte 6x8 do C-BIOS (../coco/fonte_cbios.bin; BSD-2, ver
#   ../coco/LICENCA-FONTE.txt).
# - Tabelas de cosseno (movimento do inimigo) e da explosao.
#
# Uso: python3 gera_dados.py ../original/ATAC-C.BMP ../coco/fonte_cbios.bin dados.h
import math
import sys

ACESOS = {1, 3}


def le_desenhos(caminho):
    d = open(caminho, "rb").read()
    return [[[(d[k * 70 + 4 + y * 4 + x // 4] >> (6 - 2 * (x % 4))) & 3 for x in range(16)]
             for y in range(16)] for k in range(5)]


def main():
    desenhos = le_desenhos(sys.argv[1])
    fonte = open(sys.argv[2], "rb").read()
    L = ["/* Gerado por gera_dados.py - nao edite */", ""]

    def arr(tipo, nome, vals, por=16):
        L.append(f"static const {tipo} {nome}[{len(vals)}] = {{")
        for i in range(0, len(vals), por):
            L.append("    " + ", ".join(str(v) for v in vals[i:i + por]) + ",")
        L.append("};")

    spr = []
    for px in desenhos:
        mascara = [sum(0x8000 >> x for x in range(16) if px[y][x] in ACESOS) for y in range(16)]
        for desl in range(8):
            for m in mascara:
                v = (m << 8) >> desl
                spr += [(v >> 16) & 0xFF, (v >> 8) & 0xFF, v & 0xFF]
    arr("unsigned char", "sprites", spr, 24)

    vida = desenhos[3]
    icone = []
    for y in range(16):
        m = sum(0x8000 >> x for x in range(16) if vida[y][x] in ACESOS)
        icone += [m >> 8, m & 0xFF]
    arr("unsigned char", "icone_vida", icone)
    arr("unsigned char", "fonte", list(fonte))
    arr("signed char", "cos20", [math.floor(math.cos(math.radians(4 * i)) * 20.0) for i in range(90)], 18)
    arr("signed char", "exp_dx", [math.floor(math.cos(math.radians(j * 24)) * r) for r in range(9) for j in range(15)], 15)
    arr("signed char", "exp_dy", [math.floor(math.sin(math.radians(j * 24)) * r) for r in range(9) for j in range(15)], 15)
    open(sys.argv[3], "w").write("\n".join(L) + "\n")


if __name__ == "__main__":
    main()
