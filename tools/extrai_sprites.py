# Extrai os 5 desenhos de ATAC-C.BMP (blocos getimage() do CGA) em PNGs
# de 16x16, no tamanho original, com a paleta do jogo: CGA paleta 0 de alta
# intensidade (initgraph com CGAC0): preto, verde, vermelho e amarelo.
# Gera duas versoes: fundo preto (como no jogo) e fundo transparente.
# Uso: python3 extrai_sprites.py ATAC-C.BMP pasta_de_saida
import os
import sys
from PIL import Image

PALETA = [(0, 0, 0), (0x55, 0xFF, 0x55), (0xFF, 0x55, 0x55), (0xFF, 0xFF, 0x55)]
NOMES = ["nave", "inimigo", "powerup", "vida_extra", "bonus"]

dados = open(sys.argv[1], "rb").read()
saida = sys.argv[2]
os.makedirs(os.path.join(saida, "transparente"), exist_ok=True)
pal = [c for rgb in PALETA for c in rgb]
for n, nome in enumerate(NOMES):
    bloco = dados[n * 70:(n + 1) * 70]
    w = (bloco[0] | bloco[1] << 8) + 1
    h = (bloco[2] | bloco[3] << 8) + 1
    im = Image.new("P", (w, h))
    im.putpalette(pal)
    for y in range(h):
        for x in range(w):
            b = bloco[4 + y * 4 + x // 4]
            im.putpixel((x, y), (b >> (6 - 2 * (x % 4))) & 3)
    im.save(os.path.join(saida, nome + ".png"))
    im.save(os.path.join(saida, "transparente", nome + ".png"), transparency=0)
    print(nome, w, "x", h)
