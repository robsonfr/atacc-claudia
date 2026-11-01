#!/usr/bin/env python3
"""
Monta o APK do ATAC-C sem o SDK do Android.

O SDK (aapt2, build-tools) nao estava disponivel no ambiente onde este port
foi feito, entao este script gera o que o aapt2 geraria para um app tao
simples:
  - AndroidManifest.xml no formato XML binario do Android (AXML);
  - resources.arsc com um unico recurso: o icone (drawable/icone);
  - o icone, a nave original ampliada.
Depois junta classes.dex e os assets num zip com as entradas sem compressao
alinhadas em 4 bytes (o que o zipalign faria). A assinatura e feita com o
jarsigner do JDK (esquema v1), no Makefile.

Uso:
  empacota.py base     classes.dex ../original saida-nao-assinada.apk
  empacota.py alinha   entrada.apk saida.apk
"""
import struct
import sys
import zipfile
import zlib

PACOTE = "br.etelg.atacc"
VERSAO_CODIGO = 1
VERSAO_NOME = "1.0"
MIN_SDK = 18          # assinatura v1 com SHA-256 exige Android 4.3 (API 18)
ALVO_SDK = 29         # com alvo < 30 a assinatura v1 basta

# atributos (android.R.attr, conferidos no android.jar)
A = {
    "theme": 0x01010000, "label": 0x01010001, "icon": 0x01010002, "name": 0x01010003,
    "exported": 0x01010010, "screenOrientation": 0x0101001e, "configChanges": 0x0101001f,
    "minSdkVersion": 0x0101020c, "versionCode": 0x0101021b, "versionName": 0x0101021c,
    "targetSdkVersion": 0x01010270,
}
TEMA_FULLSCREEN = 0x01030007          # @android:style/Theme.NoTitleBar.Fullscreen
ICONE = 0x7F010000                    # drawable/icone (gerado abaixo)
SENSOR_LANDSCAPE = 6
# orientation | keyboardHidden | keyboard | screenLayout | screenSize
CONFIG = 0x0080 | 0x0020 | 0x0010 | 0x0100 | 0x0400

T_REF, T_STR, T_INT, T_HEX, T_BOOL = 0x01, 0x03, 0x10, 0x11, 0x12

ANDROID_NS = "http://schemas.android.com/apk/res/android"

# (tag, [(atributo, tipo, valor)], filhos)
MANIFESTO = ("manifest", [("versionCode", T_INT, VERSAO_CODIGO), ("versionName", T_STR, VERSAO_NOME),
                          (None, "package", PACOTE)], [
    ("uses-sdk", [("minSdkVersion", T_INT, MIN_SDK), ("targetSdkVersion", T_INT, ALVO_SDK)], []),
    ("application", [("theme", T_REF, TEMA_FULLSCREEN), ("label", T_STR, "ATAC-C"), ("icon", T_REF, ICONE)], [
        ("activity", [("name", T_STR, PACOTE + ".MainActivity"), ("exported", T_BOOL, 0xFFFFFFFF),
                      ("screenOrientation", T_INT, SENSOR_LANDSCAPE), ("configChanges", T_HEX, CONFIG)], [
            ("intent-filter", [], [
                ("action", [("name", T_STR, "android.intent.action.MAIN")], []),
                ("category", [("name", T_STR, "android.intent.category.LAUNCHER")], []),
            ]),
        ]),
    ]),
])


# ---------------------------------------------------------------- utilitarios

def pool_strings(strs):
    """String pool em UTF-16 (ResStringPool)."""
    dados = b""
    ofs = []
    for s in strs:
        ofs.append(len(dados))
        u = s.encode("utf-16-le")
        dados += struct.pack("<H", len(s)) + u + b"\0\0"
    while len(dados) % 4:
        dados += b"\0"
    cab = 28
    inicio = cab + 4 * len(strs)
    corpo = b"".join(struct.pack("<I", o) for o in ofs) + dados
    return struct.pack("<HHIIIIII", 0x0001, cab, cab + len(corpo), len(strs), 0, 0, inicio, 0) + corpo


# ---------------------------------------------------------------- AXML

def axml(raiz):
    # nomes de atributos com id vem primeiro (mapa de recursos), na ordem do id
    attrs = set()

    def coleta(no):
        for a in no[1]:
            if a[0] is not None:
                attrs.add(a[0])
        for f in no[2]:
            coleta(f)
    coleta(raiz)
    nomes_attr = sorted(attrs, key=lambda n: A[n])
    strs = list(nomes_attr)

    def idx(s):
        if s not in strs:
            strs.append(s)
        return strs.index(s)

    for s in ("android", ANDROID_NS):
        idx(s)
    corpo = []

    def no(n, linha=[1]):
        tag, atributos, filhos = n
        lst = []
        for a in atributos:
            if a[0] is None:                 # atributo sem namespace (package)
                lst.append((0xFFFFFFFF, idx(a[1]), idx(a[2]), T_STR, idx(a[2]), 0))
            else:
                nome, tipo, valor = a
                bruto = idx(valor) if tipo == T_STR else 0xFFFFFFFF
                dado = idx(valor) if tipo == T_STR else valor
                lst.append((idx(ANDROID_NS), idx(nome), bruto, tipo, dado, A[nome]))
        lst.sort(key=lambda x: (x[5] == 0, x[5]))
        b = b"".join(struct.pack("<IIIHBBI", ns, nm, raw, 8, 0, tp, dt) for ns, nm, raw, tp, dt, _ in lst)
        corpo.append(struct.pack("<HHIII", 0x0102, 16, 36 + len(b), linha[0], 0xFFFFFFFF)
                     + struct.pack("<IIHHHHHH", 0xFFFFFFFF, idx(tag), 20, 20, len(lst), 0, 0, 0) + b)
        linha[0] += 1
        for f in filhos:
            no(f)
        corpo.append(struct.pack("<HHIIIII", 0x0103, 16, 24, linha[0], 0xFFFFFFFF, 0xFFFFFFFF, idx(tag)))
        linha[0] += 1

    no(raiz)
    ns_ini = struct.pack("<HHIIIII", 0x0100, 16, 24, 1, 0xFFFFFFFF, idx("android"), idx(ANDROID_NS))
    ns_fim = struct.pack("<HHIIIII", 0x0101, 16, 24, 99, 0xFFFFFFFF, idx("android"), idx(ANDROID_NS))
    mapa = struct.pack("<HHI", 0x0180, 8, 8 + 4 * len(nomes_attr)) + b"".join(
        struct.pack("<I", A[n]) for n in nomes_attr)
    tudo = pool_strings(strs) + mapa + ns_ini + b"".join(corpo) + ns_fim
    return struct.pack("<HHI", 0x0003, 8, 8 + len(tudo)) + tudo


# ---------------------------------------------------------------- resources.arsc

def arsc(caminho_icone):
    valores = pool_strings([caminho_icone])
    tipos = pool_strings(["drawable"])
    chaves = pool_strings(["icone"])
    spec = struct.pack("<HHIBBHI", 0x0202, 16, 16 + 4, 1, 0, 0, 1) + struct.pack("<I", 0)
    config = struct.pack("<I", 64) + bytes(60)
    entrada = struct.pack("<HHI", 8, 0, 0) + struct.pack("<HBBI", 8, 0, T_STR, 0)
    cab_tipo = 20 + len(config)
    corpo_tipo = struct.pack("<I", 0) + entrada
    tipo = struct.pack("<HHIBBHII", 0x0201, cab_tipo, cab_tipo + len(corpo_tipo), 1, 0, 0, 1,
                       cab_tipo + 4) + config + corpo_tipo
    nome = PACOTE.encode("utf-16-le").ljust(256, b"\0")
    cab_pac = 288
    pac_corpo = tipos + chaves + spec + tipo
    pac = struct.pack("<HHII", 0x0200, cab_pac, cab_pac + len(pac_corpo), 0x7F) + nome + struct.pack(
        "<IIIII", cab_pac, 1, cab_pac + len(tipos), 1, 0) + pac_corpo
    corpo = valores + pac
    return struct.pack("<HHII", 0x0002, 12, 12 + len(corpo), 1) + corpo


# ---------------------------------------------------------------- icone

def png(w, h, rgb):
    def bloco(tipo, d):
        return struct.pack(">I", len(d)) + tipo + d + struct.pack(">I", zlib.crc32(tipo + d) & 0xFFFFFFFF)
    linhas = b"".join(b"\0" + bytes(rgb[y * w * 3:(y + 1) * w * 3]) for y in range(h))
    return (b"\x89PNG\r\n\x1a\n" + bloco(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 2, 0, 0, 0))
            + bloco(b"IDAT", zlib.compress(linhas, 9)) + bloco(b"IEND", b""))


def icone(bmp):
    cores = [(0, 0, 0), (0x55, 0xFF, 0x55), (0xFF, 0x55, 0x55), (0xFF, 0xFF, 0x55)]
    esc, tam = 5, 96
    rgb = bytearray(tam * tam * 3)
    for y in range(16):
        for x in range(16):
            v = (bmp[4 + y * 4 + x // 4] >> (6 - 2 * (x % 4))) & 3
            for dy in range(esc):
                for dx in range(esc):
                    px, py = 8 + x * esc + dx, 8 + y * esc + dy
                    rgb[(py * tam + px) * 3:(py * tam + px) * 3 + 3] = bytes(cores[v])
    return png(tam, tam, rgb)


# ---------------------------------------------------------------- zip

def grava(zf, nome, dados, comprimir):
    info = zipfile.ZipInfo(nome, (1994, 10, 12, 0, 0, 0))
    info.compress_type = zipfile.ZIP_DEFLATED if comprimir else zipfile.ZIP_STORED
    info.external_attr = 0o644 << 16
    zf.writestr(info, dados)


def base(dex, original, saida):
    bmp = open(f"{original}/ATAC-C.BMP", "rb").read()
    with zipfile.ZipFile(saida, "w") as zf:
        grava(zf, "AndroidManifest.xml", axml(MANIFESTO), True)
        grava(zf, "classes.dex", open(dex, "rb").read(), True)
        grava(zf, "resources.arsc", arsc("res/drawable/icone.png"), False)
        grava(zf, "res/drawable/icone.png", icone(bmp), False)
        for n in ("ATAC-C.BMP", "CGA.BGI", "TRIP.CHR", "LITT.CHR", "SANS.CHR", "GOTH.CHR"):
            grava(zf, f"assets/{n}", open(f"{original}/{n}", "rb").read(), True)


def alinha(entrada, saida):
    """Como o zipalign -f 4: dados das entradas sem compressao em offset multiplo de 4."""
    zin = zipfile.ZipFile(entrada)
    with open(saida, "wb") as out:
        centrais = []
        for info in zin.infolist():
            bruto = zin.open(info).read()
            dados = bruto if info.compress_type == zipfile.ZIP_STORED else None
            if dados is None:
                # copia os bytes comprimidos sem recomprimir
                with open(entrada, "rb") as f:
                    f.seek(info.header_offset)
                    h = f.read(30)
                    nlen, elen = struct.unpack("<HH", h[26:30])
                    f.seek(info.header_offset + 30 + nlen + elen)
                    dados = f.read(info.compress_size)
            nome = info.filename.encode()
            pos = out.tell()
            extra = b""
            if info.compress_type == zipfile.ZIP_STORED:
                falta = (4 - (pos + 30 + len(nome)) % 4) % 4
                extra = b"\0" * falta
            dt = info.date_time
            dos_t = (dt[3] << 11) | (dt[4] << 5) | (dt[5] // 2)
            dos_d = ((dt[0] - 1980) << 9) | (dt[1] << 5) | dt[2]
            crc = info.CRC
            out.write(struct.pack("<IHHHHHIIIHH", 0x04034B50, 20, 0, info.compress_type, dos_t, dos_d,
                                  crc, len(dados), info.file_size, len(nome), len(extra)) + nome + extra + dados)
            centrais.append(struct.pack("<IHHHHHHIIIHHHHHII", 0x02014B50, 20, 20, 0, info.compress_type,
                                        dos_t, dos_d, crc, len(dados), info.file_size, len(nome), 0, 0, 0, 0,
                                        info.external_attr, pos) + nome)
        ini = out.tell()
        for c in centrais:
            out.write(c)
        fim = out.tell()
        out.write(struct.pack("<IHHHHIIH", 0x06054B50, 0, 0, len(centrais), len(centrais), fim - ini, ini, 0))


if __name__ == "__main__":
    if sys.argv[1] == "base":
        base(*sys.argv[2:5])
    else:
        alinha(*sys.argv[2:4])
