#!/usr/bin/env python3
# Monta atacc.tap: carregador em BASIC + bloco CODE em 32768.
#   10 BORDER 0: PAPER 0: INK 7: CLS: CLEAR 32767: LOAD "" CODE : RANDOMIZE USR 32768
# Uso: mktap.py atacc.ihx atacc.tap
import struct
import sys

ORIGEM = 0x8000


def le_ihx(caminho):
    mem = {}
    for l in open(caminho):
        l = l.strip()
        if not l.startswith(":") or int(l[7:9], 16) != 0:
            continue
        n, end = int(l[1:3], 16), int(l[3:7], 16)
        for i, b in enumerate(bytes.fromhex(l[9:9 + 2 * n])):
            mem[end + i] = b
    fim = max(a for a in mem if a < 0xC000) + 1
    if any(a >= 0xC000 for a in mem):
        sys.exit("dados acima de 0xC000 no .ihx")
    return bytes(mem.get(a, 0) for a in range(ORIGEM, fim))


def numero(n):
    # digitos em ASCII + 0x0E + forma interna de 5 bytes (inteiro pequeno)
    return str(n).encode() + bytes([0x0E, 0, 0, n & 0xFF, n >> 8, 0])


def basic():
    BORDER, PAPER, INK, CLS, CLEAR, LOAD, CODE, RANDOMIZE, USR = 0xE7, 0xDA, 0xD9, 0xFB, 0xFD, 0xEF, 0xAF, 0xF9, 0xC0
    l = (bytes([BORDER]) + numero(0) + b":" + bytes([PAPER]) + numero(0) + b":" + bytes([INK]) + numero(7)
         + b":" + bytes([CLS]) + b":" + bytes([CLEAR]) + numero(32767) + b":" + bytes([LOAD]) + b'""'
         + bytes([CODE]) + b":" + bytes([RANDOMIZE, USR]) + numero(ORIGEM) + b"\r")
    return struct.pack(">H", 10) + struct.pack("<H", len(l)) + l


def bloco(flag, dados):
    soma = flag
    for b in dados:
        soma ^= b
    corpo = bytes([flag]) + dados + bytes([soma])
    return struct.pack("<H", len(corpo)) + corpo


def cabecalho(tipo, nome, tam, p1, p2):
    return bloco(0x00, bytes([tipo]) + nome.ljust(10).encode() + struct.pack("<HHH", tam, p1, p2))


def main():
    codigo = le_ihx(sys.argv[1])
    prog = basic()
    tap = (cabecalho(0, "ATAC-C", len(prog), 10, len(prog)) + bloco(0xFF, prog)
           + cabecalho(3, "ATAC-C", len(codigo), ORIGEM, 32768) + bloco(0xFF, codigo))
    open(sys.argv[2], "wb").write(tap)
    print(f"{sys.argv[2]}: codigo de {len(codigo)} bytes em {ORIGEM} (ate {ORIGEM + len(codigo) - 1})")


if __name__ == "__main__":
    main()
