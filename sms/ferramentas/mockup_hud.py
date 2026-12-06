"""
Mockup da tela de jogo (HUD) do port de Master System, opcao H1
(textos verticais empilhados na faixa de 16 px), comparada com o original.
Gera, na pasta indicada:
  hud-original.png   o hud() do DOS em 320x200, com uma cena de jogo
  hud-h1-a.png       Master System 256x192, "ETE LAURO GOMES" embaixo
  hud-h1-b.png       Master System 256x192, "ETE LAURO GOMES" em cima
  hud-comparacao.png os tres lado a lado, ampliados 2x
Uso: python3 mockup_hud.py pasta
"""
import os
import sys
from fractions import Fraction as F

sys.path.insert(0, os.path.dirname(__file__))
import bgi                                          # noqa: E402

PRETO, VERDE, VERMELHO, AMARELO = 0, 1, 2, 3
NAVE, INIMIGO, POWERUP, VIDA, BONUS = bgi.sprites()
TRIP, GOTH = bgi.FonteChr("TRIP.CHR"), bgi.FonteChr("GOTH.CHR")

# cena de exemplo (coordenadas do jogo, iguais nas duas versoes)
SHIP_X, ENEMY = 152, (96, 58)
ITEM = (POWERUP, 180, 92)
VIDAS, SCORE, RECORD, NOME = 3, "0001250", "0005000", "ROB"


def cena(t):
    t.imagem(SHIP_X, 144, NAVE, "sprite")
    t.imagem(ENEMY[0], ENEMY[1], INIMIGO, "sprite")
    t.imagem(ITEM[1], ITEM[2], ITEM[0], "sprite")


def original():
    t = bgi.Tela(320, 200, VERMELHO)
    t.bar(10, 10, 240, 160, PRETO)
    TRIP.desenha(t, 270, 0, "ETE LAURO GOMES", PRETO, bgi.ESCALA_BGI[2], vertical=True)
    GOTH.desenha(t, 290, 0, "30 anos", PRETO, bgi.ESCALA_BGI[2], vertical=True)
    bgi.texto8x8(t, 20, 180, "SCORE :", PRETO)
    bgi.texto8x8(t, 20, 191, "RECORD:", PRETO)
    for i in range(VIDAS):
        t.imagem(i * 16 + 170, 162, VIDA, "or")
    bgi.texto8x8(t, 100, 180, SCORE, PRETO)
    bgi.texto8x8(t, 100, 191, RECORD, PRETO)
    bgi.texto8x8(t, 190, 191, NOME, VERDE)
    cena(t)
    return t


def vertical_recortado(fonte, texto, ex, ey):
    """desenha o texto vertical numa tela auxiliar e devolve so os pixels acesos"""
    aux = bgi.Tela(64, 260)
    fonte.desenha(aux, 8, 4, texto, 1, ex, ey, vertical=True)
    pts = [(x, y) for y in range(aux.h) for x in range(aux.w) if aux.pix[y][x]]
    x0, y0 = min(p[0] for p in pts), min(p[1] for p in pts)
    x1, y1 = max(p[0] for p in pts), max(p[1] for p in pts)
    return [(x - x0, y - y0) for x, y in pts], x1 - x0 + 1, y1 - y0 + 1


def master(ete_embaixo):
    t = bgi.Tela(256, 192, VERMELHO)
    t.bar(8, 8, 239, 159, PRETO)
    # faixa direita: x 240..255. Altura da letra ~ 1/2 do tamanho 1 do
    # BGI e comprimento 9/20, para os dois textos caberem em 192 linhas.
    ete, we, he = vertical_recortado(TRIP, "ETE LAURO GOMES", F(9, 20), F(1, 2))
    anos, wa, ha = vertical_recortado(GOTH, "30 anos", F(9, 20), F(1, 2))
    vao = 192 - he - ha
    margem = vao // 3
    if ete_embaixo:          # lido de baixo para cima: "ETE LAURO GOMES 30 anos"
        y_anos, y_ete = margem, 192 - margem - he
    else:
        y_ete, y_anos = margem, 192 - margem - ha
    for pts, w, y in ((ete, we, y_ete), (anos, wa, y_anos)):
        x = 240 + (16 - w) // 2
        for px, py in pts:
            t.putpixel(x + px, y + py, PRETO)
    bgi.texto8x8(t, 16, 176, "SCORE :", PRETO)
    bgi.texto8x8(t, 16, 184, "RECORD:", PRETO)
    for i in range(VIDAS):
        t.imagem(160 + i * 16, 160, VIDA, "or")
    bgi.texto8x8(t, 80, 176, SCORE, PRETO)
    bgi.texto8x8(t, 80, 184, RECORD, PRETO)
    bgi.texto8x8(t, 152, 184, NOME, VERDE)
    cena(t)
    return t


def main():
    from PIL import Image, ImageDraw
    saida = sys.argv[1]
    os.makedirs(saida, exist_ok=True)
    telas = [("hud-original.png", original(), "MS-DOS (CGA 320x200)"),
             ("hud-h1-a.png", master(True), "Master System H1-A (256x192)"),
             ("hud-h1-b.png", master(False), "Master System H1-B (256x192)")]
    for nome, t, _ in telas:
        t.png(os.path.join(saida, nome))
    # folha de comparacao, 2x, com legendas
    ims = []
    for nome, t, legenda in telas:
        ims.append((Image.open(os.path.join(saida, nome)).resize((t.w * 2, t.h * 2), Image.NEAREST), legenda))
    W = sum(i.width for i, _ in ims) + 20 * (len(ims) + 1)
    H = max(i.height for i, _ in ims) + 50
    folha = Image.new("RGB", (W, H), (40, 40, 40))
    d = ImageDraw.Draw(folha)
    x = 20
    for im, legenda in ims:
        folha.paste(im, (x, 36))
        d.text((x, 12), legenda, fill=(230, 230, 230))
        x += im.width + 20
    folha.save(os.path.join(saida, "hud-comparacao.png"))


if __name__ == "__main__":
    main()
