#!/usr/bin/env python3
# Gera coco/dados.asm: sprites, fonte e tabelas do ATAC-C para TRS-80 Color.
#
# - Sprites: os 5 desenhos de original/ATAC-C.BMP (CGA, 2 bits por pixel)
#   viram monocromaticos (acesos os pixels de cor 1 e 3, que mantem os
#   detalhes como o "P" e o "B") e sao gravados ja deslocados nas 8
#   posicoes de bit, 16 linhas x 3 bytes cada, para o desenho em XOR ser
#   rapido no 6809.
# - Fonte: 6x8 do C-BIOS (fonte_cbios.bin, caracteres 32 a 127; licenca
#   BSD-2, ver LICENCA-FONTE.txt).
# - Tabelas de cosseno (movimento do inimigo) e da explosao.
#
# Uso: python3 gera_dados.py ../original/ATAC-C.BMP fonte_cbios.bin dados.asm
import math
import sys

ACESOS = {1, 3}


def le_desenhos(caminho):
    d = open(caminho, "rb").read()
    out = []
    for k in range(5):
        b = d[k * 70:(k + 1) * 70]
        px = [[(b[4 + y * 4 + x // 4] >> (6 - 2 * (x % 4))) & 3 for x in range(16)]
              for y in range(16)]
        out.append(px)
    return out


def linhas(nome, valores, por_linha=16, tipo="FCB"):
    L = [f"{nome}:"]
    for i in range(0, len(valores), por_linha):
        L.append(f"        {tipo} " + ",".join(f"${v & 0xFF:02X}" if tipo == "FCB" else f"${v & 0xFFFF:04X}"
                                            for v in valores[i:i + por_linha]))
    return L


def main():
    desenhos = le_desenhos(sys.argv[1])
    fonte = open(sys.argv[2], "rb").read()
    L = ["; Gerado por gera_dados.py - nao edite", ""]

    # sprites pre-deslocados: SPRITES + n*384 + desloc*48 + linha*3
    spr = []
    for px in desenhos:
        mascara = [sum(0x8000 >> x for x in range(16) if px[y][x] in ACESOS) for y in range(16)]
        for desl in range(8):
            for m in mascara:
                v = (m << 8) >> desl
                spr += [(v >> 16) & 0xFF, (v >> 8) & 0xFF, v & 0xFF]
    L += linhas("SPRITES", spr, 24)

    # icone do indicador de vidas: a vida extra, 16 linhas x 2 bytes
    vida = desenhos[3]
    icone = []
    for y in range(16):
        m = sum(0x8000 >> x for x in range(16) if vida[y][x] in ACESOS)
        icone += [m >> 8, m & 0xFF]
    L += linhas("ICONE_VIDA", icone, 16)

    L += linhas("FONTE", list(fonte), 16)

    cos20 = [math.floor(math.cos(math.radians(4 * i)) * 20.0) for i in range(90)]
    L += linhas("COS20", cos20, 18)
    exp_dx = [math.floor(math.cos(math.radians(j * 24)) * r) for r in range(9) for j in range(15)]
    exp_dy = [math.floor(math.sin(math.radians(j * 24)) * r) for r in range(9) for j in range(15)]
    L += linhas("EXP_DX", exp_dx, 15)
    L += linhas("EXP_DY", exp_dy, 15)
    open(sys.argv[3], "w").write("\n".join(L) + "\n")


if __name__ == "__main__":
    main()
