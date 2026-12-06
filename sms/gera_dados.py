#!/usr/bin/env python3
"""
Gera os dados do ATAC-C para Master System a partir dos arquivos originais
(original/ATAC-C.BMP, CGA.BGI e as fontes .CHR da Borland).

Saidas (na pasta indicada):
  dados.h, dados.c    fontes, sprites, mascaras, tabelas e o indice das telas
  bancoN.c            tiles (2 bits por pixel) e mapas das telas, um arquivo
                      por banco de 16 KB da ROM (compilado com --constseg BANKN)
  telas/*.png         as telas como ficaram, para conferir

Coordenadas: as telas desenhadas para 320 colunas sao reduzidas para 256
(x * 4/5) e as fontes vetoriais sao desenhadas ja nessa escala; a area de
jogo e o HUD ficam 1:1 com o original (doc 07).

Uso: python3 gera_dados.py pasta_de_saida
"""
import math
import os
import struct
import sys
from fractions import Fraction as F

sys.path.insert(0, os.path.join(os.path.dirname(__file__), "ferramentas"))
import bgi                                                   # noqa: E402

PRETO, VERDE, VERMELHO, AMARELO = 0, 1, 2, 3
NAVE, INIMIGO, POWERUP, VIDA, BONUS = SPR = bgi.sprites()
TRIP, GOTH, SANS, LITT = (bgi.FonteChr(n) for n in ("TRIP.CHR", "GOTH.CHR", "SANS.CHR", "LITT.CHR"))
E = bgi.ESCALA_BGI
X = F(4, 5)                                                  # 320 -> 256 colunas
FONTE8 = bgi.fonte_padrao()
FONTE6 = bgi.fonte6x8()

# limites de tiles por tela (doc 02): a VRAM tem 448 tiles
T_FONTES, T_POOL, T_SPR = 296, 360, 424      # inicio das areas fixas
LIMITE_COM_FONTES = T_FONTES                 # telas que usam fontes em tempo de execucao
LIMITE_COM_POOL = T_POOL                     # telas que so usam a reserva (abertura)


def sx(x):
    """x do original (320 colunas) -> x do Master System"""
    return int(round(x * 4 / 5))


def centro6(s):
    """puttextcentered() com a fonte padrao, na fonte 6x8: (getmaxx - w) / 2"""
    return (255 - 6 * len(s)) // 2


def vetorial(t, fonte, x, y, s, cor, tam, centro=False, reduz=True, recorte=None):
    """outtextxy() de uma fonte vetorial; com reduz, a largura vai a 4/5.
    centro: puttextcentered() (x = (getmaxx - largura) / 2)."""
    ex = E[tam] * X if reduz else E[tam]
    ey = E[tam]
    if centro:
        w = fonte.largura_texto(s, ex)
        x = ((255 if reduz else 319) - w) // 2
    if recorte is None:
        return fonte.desenha(t, x, y, s, cor, ex, ey)
    aux = bgi.Tela(t.w, t.h)
    fonte.desenha(aux, x, y, s, 1, ex, ey)
    x0, y0, x1, y1 = recorte
    for yy in range(max(0, y0), min(t.h, y1 + 1)):
        for xx in range(max(0, x0), min(t.w, x1 + 1)):
            if aux.pix[yy][xx]:
                t.pix[yy][xx] = cor


# ---------------------------------------------------------------- telas

def tela_titulos():
    """estado final da abertura: ETE LAURO GOMES e 30 anos revelados (doc 05)"""
    t = bgi.Tela(256, 192)
    # o original grava cada coluna em x+47 (7 pixels a direita de onde o texto
    # foi escrito em intro()), sem a linha de cima (h vai de 25 a 1)
    vetorial(t, TRIP, sx(47), 10, "ETE LAURO GOMES", AMARELO, 3, recorte=(sx(47), 11, sx(266), 35))
    # "30 anos": guardado de y = 120 a 184 (65 linhas), x de 10 a 314
    vetorial(t, GOTH, sx(20), 100, "30 anos", VERMELHO, 8, recorte=(sx(10), 120, sx(314), 184))
    return t


def tela_creditos():
    t = bgi.Tela(256, 192)
    h = (GOTH.topo - GOTH.descida) * E[2]
    h = int(h)
    a = h + 42
    vetorial(t, GOTH, 0, 40, "Robson dos Santos Franca", AMARELO, 2, centro=True)
    vetorial(t, GOTH, 0, a, "Ricardo S. Silva", AMARELO, 2, centro=True)
    vetorial(t, GOTH, 0, a + h + 2, "e Roger Alvarenga", AMARELO, 2, centro=True)
    vetorial(t, TRIP, 0, 150, "APRESENTAM ...", AMARELO, 3, centro=True)
    return t


def tela_titulo():
    t = bgi.Tela(256, 192)
    vetorial(t, TRIP, 0, 20, "ATAC-C", VERMELHO, 5, centro=True)
    x = int((TRIP.topo - TRIP.descida) * E[5])
    t.line(sx(10), x + 23, sx(300), x + 23, VERMELHO)
    t.line(sx(10), x + 26, sx(300), x + 26, VERMELHO)
    # o BGI nao desenha o caractere que nao cabe inteiro: a 1a linha perde ".."
    # (no PC, x = 5 + 41 * 8 passa de 320: so 39 caracteres aparecem)
    bgi.texto6x8(t, sx(5), 80, "ATAC-C(c) Todos os direitos reservados..."[:39], AMARELO, FONTE6)
    bgi.texto6x8(t, sx(5), 90, "... a turma 2o. O da area de PD e", AMARELO, FONTE6)
    bgi.texto6x8(t, sx(5), 100, " a ETE LAURO GOMES pelos seus 30 anos", AMARELO, FONTE6)
    s = "Pressione um botao para seguir..."
    bgi.texto6x8(t, centro6(s), 150, s, AMARELO, FONTE6)
    return t


def tela_personagens():
    t = bgi.Tela(256, 192)
    s = "Personagens e valores :"
    bgi.texto6x8(t, centro6(s), 10, s, AMARELO, FONTE6)
    itens = [(NAVE, 40, 40, "Sua Nave"), (INIMIGO, 60, 60, "O Inimigo: 100 pontos"),
             (POWERUP, 80, 85, "Power Up: 50 pontos + poder de fogo"),
             (VIDA, 100, 105, "Vida Extra: Mais uma vida"), (BONUS, 120, 125, "Bonus: 1000 pontos")]
    for img, yi, yt, txt in itens:
        t.imagem(sx(10), yi, img, "copy")
        bgi.texto6x8(t, sx(40), yt, txt, AMARELO, FONTE6)
    vetorial(t, SANS, 0, 160, "Pressione um botao...", AMARELO, 1, centro=True)
    return t


def tela_velocidade():
    t = bgi.Tela(256, 192)
    vetorial(t, TRIP, 0, 20, "Selecione a velocidade", AMARELO, 1, centro=True)
    for i, s in enumerate(("1. Lento", "2. Medio", "3. Rapido")):
        vetorial(t, TRIP, sx(15), 40 + 20 * i, s, AMARELO, 1)
    vetorial(t, TRIP, 0, 140, "Pressione um botao", AMARELO, 1, centro=True)
    return t


def tela_dificuldade():
    t = bgi.Tela(256, 192)
    vetorial(t, GOTH, 0, 20, "Escolha a dificuldade", AMARELO, 4, centro=True)
    # o outtextxy herda a fonte do puttextcentered anterior (Gothic 4)
    vetorial(t, GOTH, sx(20), 60, "1. Facil", AMARELO, 4)
    vetorial(t, GOTH, sx(20), 100, "2. Dificil", AMARELO, 4)
    vetorial(t, TRIP, 0, 140, "Pressione um botao", AMARELO, 1, centro=True)
    return t


INSTRUCOES = [
    "Seu objetivo e' destruir as naves",
    "inimigas que sobrevoam sobre voce.",
    ".Para isso voce dispoe de um canhao",
    " de longo alcance. Aperte <1> p/ ",
    "atirar. Utilize tambem o direcional",
    "para se mover. Se destruir o",
    "(P) obtera mais dois tiros extras.",
    "Ha', entretanto, um porem... se 5 ",
    "naves descerem para o fim da tela...",
    "GAME OVER!! Tem um indicador abaixo ",
    "que indica as naves que desceram,so",
    "que ao contrario... Assim se tem 2 ",
    "naves significa que 3 ja desceram...",
    "De vez em quando esse simbolo cai na",
    "tela. Se destrui-lo, voce \"ganha\" 3 vi-",
    "das extras. Tem tambem um (B) que da ",
    "1000 pontos se voce destrui-lo",
]


def tela_instrucoes():
    t = bgi.Tela(256, 192)
    # settextjustify(CENTER_TEXT, BOTTOM_TEXT): o texto fica acima de y.
    # Tudo desce 4 pixels para as linhas coincidirem com as celulas de 8x8:
    # sem isso, cada linha ocupa duas fileiras de tiles e a tela passa do limite.
    d = -8 + 4
    s = "Instrucoes"
    bgi.texto6x8(t, sx(160) - (6 * len(s) - 1) // 2, 10 + d, s, VERDE, FONTE6)
    for i, s in enumerate(INSTRUCOES):
        bgi.texto6x8(t, sx(2), 20 + 8 * i + d, s, VERDE, FONTE6)
    bgi.texto6x8(t, sx(42), 156 + d, "B O A   S O R T E   ! ! !", VERDE, FONTE6)
    s = "Pressione um botao para comecar..."
    bgi.texto6x8(t, sx(160) - (6 * len(s) - 1) // 2, 170 + d, s, VERDE, FONTE6)
    return t


def textos_verticais(t):
    """H1-A: "ETE LAURO GOMES" embaixo e "30 anos" em cima, na faixa x 240..255"""
    def recorta(fonte, s):
        aux = bgi.Tela(64, 260)
        fonte.desenha(aux, 8, 4, s, 1, F(9, 20), F(1, 2), vertical=True)
        pts = [(x, y) for y in range(aux.h) for x in range(aux.w) if aux.pix[y][x]]
        x0, y0 = min(p[0] for p in pts), min(p[1] for p in pts)
        x1, y1 = max(p[0] for p in pts), max(p[1] for p in pts)
        return [(x - x0, y - y0) for x, y in pts], x1 - x0 + 1, y1 - y0 + 1
    ete, we, he = recorta(TRIP, "ETE LAURO GOMES")
    anos, wa, ha = recorta(GOTH, "30 anos")
    margem = (192 - he - ha) // 3
    for pts, w, y in ((anos, wa, margem), (ete, we, 192 - margem - he)):
        for px, py in pts:
            t.putpixel(240 + (16 - w) // 2 + px, y + py, PRETO)


def tela_hud():
    t = bgi.Tela(256, 192, VERMELHO)
    t.bar(8, 8, 239, 159, PRETO)
    textos_verticais(t)
    bgi.texto8x8(t, 16, 176, "SCORE :", PRETO, FONTE8)
    bgi.texto8x8(t, 16, 184, "RECORD:", PRETO, FONTE8)
    return t


def sobreposicao(texto):
    """GAME OVER / PARABENS ! e "Aperte um botao p/ recomecar..." sobre o HUD (1:1)"""
    t = tela_hud()
    # settextjustify(CENTER_TEXT, CENTER_TEXT) em (125, 75), Triplex 4
    w = TRIP.largura_texto(texto, E[4])
    base_centro = int((TRIP.topo + TRIP.descida) * E[4] / 2)
    x = 125 - (w - 1) // 2
    y = 75 + base_centro - int((TRIP.topo - TRIP.descida) * E[4])
    TRIP.desenha(t, x, y, texto, VERMELHO, E[4])
    s = "Aperte um botao p/ recomecar..."
    vetorial(t, LITT, 0, 150, s, VERDE, 3, centro=True, reduz=False)
    return t


# ---------------------------------------------------------------- tiles

def tile_2bpp(t, cx, cy):
    b = bytearray()
    for r in range(8):
        p0 = p1 = 0
        for c in range(8):
            v = t.pix[cy * 8 + r][cx * 8 + c]
            assert v < 4, "telas usam so as cores 0-3"
            if v & 1:
                p0 |= 0x80 >> c
            if v & 2:
                p1 |= 0x80 >> c
        b += bytes((p0, p1))
    return bytes(b)


def corta(t, limite, nome):
    tiles, idx, mapa = [bytes(16)], {bytes(16): 0}, []
    for cy in range(24):
        for cx in range(32):
            tb = tile_2bpp(t, cx, cy)
            if tb not in idx:
                idx[tb] = len(tiles)
                tiles.append(tb)
            mapa.append(idx[tb])
    assert len(tiles) <= limite, f"{nome}: {len(tiles)} tiles (limite {limite})"
    return tiles, mapa


def corta_sobreposicao(t, base, nome):
    """so as celulas que mudam em relacao ao HUD; mapa 0 = manter"""
    hud = tela_hud()
    tiles, idx, mapa = [], {}, []
    for cy in range(24):
        for cx in range(32):
            tb = tile_2bpp(t, cx, cy)
            if tb == tile_2bpp(hud, cx, cy):
                mapa.append(0)
                continue
            if tb not in idx:
                idx[tb] = len(tiles)
                tiles.append(tb)
            mapa.append(base + idx[tb])
    return tiles, mapa


# ---------------------------------------------------------------- tabelas

def f32(v):
    return struct.unpack("f", struct.pack("f", v))[0]


def tabela_cosseno():
    """enemy_x = cos(enemy_y * 4 / DEG_TO_RAD) * 20 + enemy_center, guardado
    em float (32 bits). Para cada y: parte inteira (floor) e se ha fracao,
    conferido para todos os centros possiveis (10..223), fora dos casos
    limitados a 11 e 224 pelo jogo."""
    res = []
    for y in range(129):
        v = math.cos(y * 4.0 / 57.29577951308232) * 20.0
        casos = set()
        for c in range(10, 224):
            e = f32(c + v)
            if e < 11 or e > 224:
                continue                      # o jogo limita a 11..224
            fl = math.floor(e)
            casos.add((fl - c, 1 if e != fl else 0))
        assert len(casos) == 1, f"cosseno: y={y} depende do centro: {casos}"
        fl, fr = casos.pop()
        res.append(fl * 2 + fr)
    return res


def tabela_explosao():
    """x1 = cos(ang) * r + x, ang = j * 24 / DEG_TO_RAD em float; putpixel trunca"""
    dx, dy = [], []
    for r in range(9):
        for j in range(15):
            ang = f32(j * 24 / 57.29577951308232)
            for lista, v in ((dx, math.cos(ang) * r), (dy, math.sin(ang) * r)):
                lista.append(math.floor(f32(128 + v)) - 128)
    return dx, dy


# ---------------------------------------------------------------- sprites

SETA = ["........", ".3......", ".33.....", ".333....", ".3333...", ".333....", ".33.....", ".3......"]


def tiles_4bpp_8x8(px):
    """px: 8 linhas de 8 indices -> 32 bytes no formato do VDP"""
    b = bytearray()
    for r in range(8):
        for plano in range(4):
            b.append(sum(0x80 >> c for c in range(8) if (px[r][c] >> plano) & 1))
    return bytes(b)


def sprites_4bpp():
    b = bytearray()
    seta = [[int(ch) if ch != "." else 0 for ch in linha] for linha in SETA] + [[0] * 8] * 8
    seta = [linha + [0] * 8 for linha in seta]
    for img in SPR + [seta]:
        for c0 in (0, 8):                    # coluna esquerda, depois direita
            for r0 in (0, 8):                # tile de cima, depois de baixo
                b += tiles_4bpp_8x8([img[r0 + r][c0:c0 + 8] for r in range(8)])
    return bytes(b)


def mascaras():
    m = []
    for img in SPR:
        for linha in img:
            v = sum(0x8000 >> x for x in range(16) if linha[x])
            m += [v >> 8, v & 0xFF]
    return m


def icone_vida():
    """os 4 tiles (2x2) do indicador de vidas: vida extra com OR sobre o vermelho"""
    t = bgi.Tela(16, 16, VERMELHO)
    t.imagem(0, 0, VIDA, "or")
    return b"".join(tile_2bpp(t, cx, cy) for cx, cy in ((0, 0), (1, 0), (0, 1), (1, 1)))


def tabela_psg():
    """N do SN76489 para sound(300..799), em 256 passos: f = 3579545 / (32 N)"""
    return [round(3579545 / (32 * (300 + i * 500 // 256))) for i in range(256)]


# ---------------------------------------------------------------- saida C

def bytes_c(nome, dados, tipo="unsigned char", static=False):
    linhas = [f"{'static ' if static else ''}const {tipo} {nome}[{len(dados)}] = {{"]
    for i in range(0, len(dados), 16):
        linhas.append("    " + ", ".join(f"0x{v & 0xFF:02X}" if tipo == "unsigned char" else str(v)
                                         for v in dados[i:i + 16]) + ",")
    linhas.append("};")
    return linhas


def main():
    saida = sys.argv[1]
    os.makedirs(os.path.join(saida, "telas"), exist_ok=True)

    telas = [
        ("TITULOS", tela_titulos(), LIMITE_COM_POOL),
        ("CREDITOS", tela_creditos(), T_SPR),
        ("TITULO", tela_titulo(), T_SPR),
        ("PERSONAGENS", tela_personagens(), T_SPR),
        ("VELOCIDADE", tela_velocidade(), T_SPR),
        ("DIFICULDADE", tela_dificuldade(), T_SPR),
        ("INSTRUCOES", tela_instrucoes(), T_SPR),
        ("HUD", tela_hud(), LIMITE_COM_FONTES),
    ]
    blocos = []          # (nome, tiles, mapa)
    n_hud = None
    for nome, t, lim in telas:
        t.png(os.path.join(saida, "telas", nome.lower() + ".png"))
        tiles, mapa = corta(t, lim, nome)
        print(f"  {nome:12s} {len(tiles):3d} tiles")
        blocos.append((nome, tiles, mapa))
        if nome == "HUD":
            n_hud = len(tiles)
    for nome, texto in (("GAMEOVER", "GAME OVER"), ("PARABENS", "PARABENS !")):
        t = sobreposicao(texto)
        t.png(os.path.join(saida, "telas", nome.lower() + ".png"))
        tiles, mapa = corta_sobreposicao(t, n_hud, nome)
        assert n_hud + len(tiles) <= T_FONTES, f"{nome}: nao cabe ({n_hud}+{len(tiles)})"
        print(f"  {nome:12s} {len(tiles):3d} tiles (a partir de {n_hud})")
        blocos.append((nome, tiles, mapa))

    # distribui os blocos pelos bancos 2, 3, ... (16 KB cada)
    bancos, atual, ocupado = [[]], 2, 0
    onde = {}
    for nome, tiles, mapa in blocos:
        tam = 16 * len(tiles) + 2 * 768
        if ocupado + tam > 16384:
            bancos.append([])
            atual += 1
            ocupado = 0
        bancos[-1].append((nome, tiles, mapa))
        onde[nome] = atual
        ocupado += tam
    for i, lista in enumerate(bancos):
        n = i + 2
        L = [f"/* Gerado por gera_dados.py - nao edite. Banco {n} da ROM. */", ""]
        for nome, tiles, mapa in lista:
            L += bytes_c(f"tiles_{nome.lower()}", b"".join(tiles))
            L += bytes_c(f"mapa_{nome.lower()}", mapa, "unsigned int")
            L.append("")
        open(os.path.join(saida, f"banco{n}.c"), "w").write("\n".join(L) + "\n")

    dx, dy = tabela_explosao()
    H = ["/* Gerado por gera_dados.py - nao edite */", "#ifndef DADOS_H", "#define DADOS_H", "",
         f"#define T_FONTES {T_FONTES}", f"#define T_POOL {T_POOL}", f"#define T_SPR {T_SPR}",
         f"#define N_BANCOS {len(bancos)}", ""]
    C = ["/* Gerado por gera_dados.py - nao edite */", '#include "dados.h"', ""]
    for k, (nome, tiles, mapa) in enumerate(blocos):
        H.append(f"#define TELA_{nome} {k}")
        H.append(f"extern const unsigned char tiles_{nome.lower()}[];")
        H.append(f"extern const unsigned int mapa_{nome.lower()}[];")
    H.append(f"#define N_TELAS {len(blocos)}")
    H.append("extern const unsigned char * const tela_tiles[];")
    H.append("extern const unsigned int * const tela_mapa[];")
    H.append("extern const unsigned int tela_ntiles[];")
    H.append("extern const unsigned char tela_banco[];")
    C.append("const unsigned char * const tela_tiles[] = { " + ", ".join(f"tiles_{n.lower()}" for n, _, _ in blocos) + " };")
    C.append("const unsigned int * const tela_mapa[] = { " + ", ".join(f"mapa_{n.lower()}" for n, _, _ in blocos) + " };")
    C.append("const unsigned int tela_ntiles[] = { " + ", ".join(str(len(t)) for _, t, _ in blocos) + " };")
    C.append("const unsigned char tela_banco[] = { " + ", ".join(str(onde[n]) for n, _, _ in blocos) + " };")
    for nome, dados, tipo in (("fonte8", FONTE8[256:1024], "unsigned char"),
                              ("fonte6", FONTE6, "unsigned char"),
                              ("sprites", sprites_4bpp(), "unsigned char"),
                              ("mascaras", mascaras(), "unsigned char"),
                              ("icone_vida", icone_vida(), "unsigned char"),
                              ("cosseno", tabela_cosseno(), "signed char"),
                              ("exp_dx", dx, "signed char"),
                              ("exp_dy", dy, "signed char"),
                              ("psg_bipe", tabela_psg(), "unsigned int"),
                              ("rand_m35", [v * 0x35 for v in range(256)], "unsigned int"),
                              ("rand_m4e", [v * 0x4E for v in range(256)], "unsigned int"),
                              ("rand_m5a", [v * 0x5A for v in range(256)], "unsigned int")):
        H.append(f"extern const {tipo} {nome}[{len(dados)}];")
        C += bytes_c(nome, dados, tipo)
    H += ["", "#endif"]
    open(os.path.join(saida, "dados.h"), "w").write("\n".join(H) + "\n")
    open(os.path.join(saida, "dados.c"), "w").write("\n".join(C) + "\n")
    print(f"  {len(bancos)} banco(s) de dados: {', '.join(str(i + 2) for i in range(len(bancos)))}")


if __name__ == "__main__":
    main()
