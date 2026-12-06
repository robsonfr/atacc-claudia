"""
Recursos graficos do ATAC-C original, para os scripts do port de Master System.

- Fontes vetoriais do BGI (.CHR da Borland), desenhadas como o BGI faz
  (mesma logica do port de Android, conferida no DOSBox), mas com escala
  livre em x e em y, para reduzir as telas de 320 para 256 colunas.
- Fonte padrao 8x8 do BGI (40h-7Fh do CGA.BGI; 20h-3Fh redesenhados no
  estilo da ROM do PC, copiados de android/src/.../Bgi.java).
- Fonte 6x8 do C-BIOS (a mesma dos ports de MSX, ZX e CoCo).
- Os 5 desenhos de ATAC-C.BMP.

Uma "Tela" e uma matriz de indices de cor (0..15) com putpixel/line/bar.
"""
import os
import re
from fractions import Fraction

RAIZ = os.path.normpath(os.path.join(os.path.dirname(__file__), "..", ".."))
ORIGINAL = os.path.join(RAIZ, "original")

# cores CGA, paleta 0 de alta intensidade, e as mesmas no Master System
RGB = [(0, 0, 0), (0x55, 0xFF, 0x55), (0xFF, 0x55, 0x55), (0xFF, 0xFF, 0x55)]

# escala das fontes vetoriais por tamanho do BGI (1 a 10)
ESCALA_BGI = [None, Fraction(3, 5), Fraction(2, 3), Fraction(3, 4), Fraction(1),
              Fraction(4, 3), Fraction(5, 3), Fraction(2), Fraction(5, 2), Fraction(3), Fraction(4)]


def _le(nome):
    with open(os.path.join(ORIGINAL, nome), "rb") as f:
        return f.read()


class Tela:
    def __init__(self, largura, altura, fundo=0):
        self.w, self.h = largura, altura
        self.pix = [[fundo] * largura for _ in range(altura)]

    def putpixel(self, x, y, c):
        if 0 <= x < self.w and 0 <= y < self.h:
            self.pix[y][x] = c

    def getpixel(self, x, y):
        return self.pix[y][x] if 0 <= x < self.w and 0 <= y < self.h else 0

    def line(self, x1, y1, x2, y2, c):
        dx, sx = abs(x2 - x1), 1 if x1 < x2 else -1
        dy, sy = -abs(y2 - y1), 1 if y1 < y2 else -1
        err = dx + dy
        while True:
            self.putpixel(x1, y1, c)
            if x1 == x2 and y1 == y2:
                break
            e2 = 2 * err
            if e2 >= dy:
                err += dy
                x1 += sx
            if e2 <= dx:
                err += dx
                y1 += sy

    def bar(self, l, t, r, b, c):
        for y in range(min(t, b), max(t, b) + 1):
            for x in range(min(l, r), max(l, r) + 1):
                self.putpixel(x, y, c)

    def imagem(self, x, y, img, modo="copy"):
        """img: lista de linhas de indices 0..3 (sprite)"""
        for j, linha in enumerate(img):
            for i, c in enumerate(linha):
                if modo == "copy":
                    self.putpixel(x + i, y + j, c)
                elif modo == "or":
                    self.putpixel(x + i, y + j, self.getpixel(x + i, y + j) | c)
                elif c:                                  # "sprite": 0 transparente
                    self.putpixel(x + i, y + j, c)

    def png(self, caminho, paleta=RGB, ampliacao=1):
        from PIL import Image
        im = Image.new("RGB", (self.w, self.h))
        im.putdata([paleta[c] for linha in self.pix for c in linha])
        if ampliacao != 1:
            im = im.resize((self.w * ampliacao, self.h * ampliacao), Image.NEAREST)
        im.save(caminho)


class FonteChr:
    def __init__(self, nome):
        d = _le(nome)
        z = d.index(0x1A)
        cab = d[z + 1] | d[z + 2] << 8
        self.quantos = d[cab + 1] | d[cab + 2] << 8
        self.primeiro = d[cab + 4]
        desl = d[cab + 5] | d[cab + 6] << 8
        s8 = lambda b: b - 256 if b > 127 else b
        self.topo, self.base, self.descida = s8(d[cab + 8]), s8(d[cab + 9]), s8(d[cab + 10])
        tab_desl = cab + 16
        tab_larg = tab_desl + 2 * self.quantos
        self.largura, self.tracos = [], []
        s7 = lambda b: (b & 0x7F) - 128 if b & 0x40 else b & 0x7F
        for c in range(self.quantos):
            self.largura.append(d[tab_larg + c])
            p = cab + desl + (d[tab_desl + 2 * c] | d[tab_desl + 2 * c + 1] << 8)
            t = []
            while p + 1 < len(d):
                b1, b2 = d[p], d[p + 1]
                p += 2
                cmd = (b1 >> 7) << 1 | (b2 >> 7)
                if cmd == 0:
                    break
                t.append((cmd, s7(b1), s7(b2)))
            self.tracos.append(t)

    def indice(self, ch):
        c = ord(ch) - self.primeiro
        return c if 0 <= c < self.quantos else -1

    def largura_texto(self, s, ex):
        return int(sum(self.largura[c] for c in map(self.indice, s) if c >= 0) * ex)

    def desenha(self, tela, x, y, s, cor, ex, ey=None, vertical=False, centro_h=False):
        """Como outtextxy() com TOP_TEXT (padrao do jogo). ex/ey: escala
        (Fraction) em x e y do texto; no BGI as duas sao iguais. Com
        vertical=True o texto e lido de baixo para cima (VERT_DIR)."""
        ey = ex if ey is None else ey
        w = self.largura_texto(s, ex)
        desl = -((w - 1) // 2) if centro_h else 0
        base = int((self.topo - self.descida) * ey)
        if vertical:
            ox, oy = x + base, y + w + desl
        else:
            ox, oy = x + desl, y + base
        av = Fraction(0)
        for ch in s:
            c = self.indice(ch)
            if c < 0:
                continue
            px = py = 0
            for cmd, tx, ty in self.tracos[c]:
                gx, gy = int(av + tx * ex), int(ty * ey)
                sx, sy = (ox - gy, oy - gx) if vertical else (ox + gx, oy - gy)
                if cmd == 3:
                    tela.line(px, py, sx, sy, cor)
                px, py = sx, sy
            av += int(self.largura[c] * ex)
        return w


def fonte_padrao():
    """1024 bytes: fonte 8x8 do BGI para os caracteres 0..127"""
    f = bytearray(1024)
    cga = _le("CGA.BGI")
    f[0x200:0x400] = cga[0xB7D + 0x200:0xB7D + 0x400]
    java = open(os.path.join(RAIZ, "android", "src", "br", "etelg", "atacc", "Bgi.java")).read()
    bloco = java[java.index("FONTE_20_3F"):]
    bloco = bloco[:bloco.index("};")]
    f[0x100:0x200] = bytes(int(h, 16) for h in re.findall(r"0x([0-9a-fA-F]{2})", bloco))
    return bytes(f)


def texto8x8(tela, x, y, s, cor, fonte=None):
    fonte = fonte or fonte_padrao()
    for i, ch in enumerate(s):
        for lin in range(8):
            b = fonte[(ord(ch) & 0x7F) * 8 + lin]
            for col in range(8):
                if b & (0x80 >> col):
                    tela.putpixel(x + i * 8 + col, y + lin, cor)
    return 8 * len(s)


def fonte6x8():
    with open(os.path.join(RAIZ, "coco", "fonte_cbios.bin"), "rb") as f:
        return f.read()                        # 96 caracteres (20h-7Fh), 8 bytes cada


def texto6x8(tela, x, y, s, cor, fonte=None):
    fonte = fonte or fonte6x8()
    for i, ch in enumerate(s):
        o = (ord(ch) - 32) * 8
        for lin in range(8):
            b = fonte[o + lin]
            for col in range(6):
                if b & (0x80 >> col):
                    tela.putpixel(x + i * 6 + col, y + lin, cor)
    return 6 * len(s)


def sprites():
    """[nave, inimigo, powerup, vida_extra, bonus], cada um 16 linhas de 16 indices"""
    d = _le("ATAC-C.BMP")
    res = []
    for n in range(5):
        b = d[n * 70:(n + 1) * 70]
        res.append([[(b[4 + y * 4 + x // 4] >> (6 - 2 * (x % 4))) & 3 for x in range(16)] for y in range(16)])
    return res
