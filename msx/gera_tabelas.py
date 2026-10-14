#!/usr/bin/env python3
# Gera msx/tabelas.h a partir dos sprites originais (original/ATAC-C.BMP).
#
# ATAC-C.BMP: 5 blocos de getimage() CGA de 16x16, 2 bits por pixel (70 bytes).
# No MSX 1 cada sprite tem uma unica cor, entao cada desenho vira 2 ou 3
# sprites sobrepostos (um por cor). Tambem gera as mascaras usadas na colisao
# e as tabelas de seno/cosseno que substituem o ponto flutuante do original.
#
# Uso: python3 gera_tabelas.py ../original/ATAC-C.BMP tabelas.h
import math
import sys

# cores CGA (paleta 0) -> cores do MSX
VERDE, VERMELHO, AMARELO = 2, 8, 10

# para cada desenho: lista de camadas (valores de pixel CGA, cor MSX)
# A nave anda sozinha nas suas linhas e pode usar 3 sprites. Inimigo e itens
# descem lado a lado, entao usam 2 sprites cada (limite de 4 por linha).
CAMADAS = [
    ("NAVE",      [({3}, AMARELO), ({2}, VERMELHO), ({1}, VERDE)]),
    ("INIMIGO",   [({2, 3}, VERMELHO), ({1}, VERDE)]),
    ("POWERUP",   [({2, 3}, VERMELHO), ({1}, VERDE)]),
    ("VIDAEXTRA", [({2, 3}, AMARELO), ({1}, VERDE)]),
    ("BONUS",     [({2, 3}, VERMELHO), ({1}, VERDE)]),
]


def le_desenhos(caminho):
    d = open(caminho, "rb").read()
    desenhos = []
    for k in range(5):
        b = d[k * 70:(k + 1) * 70]
        assert b[0] == 15 and b[2] == 15, "bloco getimage inesperado"
        px = [[(b[4 + y * 4 + x // 4] >> (6 - 2 * (x % 4))) & 3 for x in range(16)]
              for y in range(16)]
        desenhos.append(px)
    return desenhos


def padrao_msx(px, valores):
    # sprite 16x16 do TMS9918: quadrantes sup-esq, inf-esq, sup-dir, inf-dir
    out = []
    for x0 in (0, 8):
        for y in range(16):
            v = 0
            for x in range(8):
                if px[y][x0 + x] in valores:
                    v |= 0x80 >> x
            out.append(v)
    return out


def main():
    desenhos = le_desenhos(sys.argv[1])
    padroes, cores, primeira, ncam, mascaras = [], [], [], [], []
    for (nome, camadas), px in zip(CAMADAS, desenhos):
        primeira.append(len(cores))
        ncam.append(len(camadas))
        for valores, cor in camadas:
            padroes += padrao_msx(px, valores)
            cores.append(cor)
        mascaras.append([sum(0x8000 >> x for x in range(16) if px[y][x]) for y in range(16)])
    # icone do indicador de vidas: pixels que ficam amarelos no OR com o vermelho
    vida = desenhos[3]
    icone = [sum(0x8000 >> x for x in range(16) if vida[y][x] & 1) for y in range(16)]

    # inimigo: x = cos(y * 4 graus) * 20 + base, truncado como o __ftol do Turbo C
    cos20 = [math.floor(math.cos(math.radians(4 * i)) * 20.0) for i in range(90)]
    # explosao: 15 raios a cada 24 graus, distancias 0..8
    exp_dx = [[math.floor(math.cos(math.radians(j * 24)) * r) for j in range(15)] for r in range(9)]
    exp_dy = [[math.floor(math.sin(math.radians(j * 24)) * r) for j in range(15)] for r in range(9)]

    L = ["/* Gerado por gera_tabelas.py - nao edite */", ""]
    for i, (nome, _) in enumerate(CAMADAS):
        L.append(f"#define {nome} {i}")
    L.append(f"#define N_CAMADAS {len(cores)}")
    L.append("")

    def arr(tipo, nome, vals, por_linha=16):
        L.append(f"const {tipo} {nome}[{len(vals)}] = {{")
        for i in range(0, len(vals), por_linha):
            L.append("    " + ", ".join(str(v) for v in vals[i:i + por_linha]) + ",")
        L.append("};")

    arr("unsigned char", "spr_padroes", padroes)
    arr("unsigned char", "spr_cor", cores)
    arr("unsigned char", "spr_primeira", primeira)
    arr("unsigned char", "spr_ncamadas", ncam)
    arr("unsigned int", "spr_mascara", [m for ms in mascaras for m in ms], 8)
    arr("unsigned int", "icone_vida", icone, 8)
    arr("signed char", "cos20", cos20, 18)
    arr("signed char", "exp_dx", [v for row in exp_dx for v in row], 15)
    arr("signed char", "exp_dy", [v for row in exp_dy for v in row], 15)
    open(sys.argv[2], "w").write("\n".join(L) + "\n")


if __name__ == "__main__":
    main()
