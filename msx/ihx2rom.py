#!/usr/bin/env python3
# Converte o .ihx do SDCC num cartucho ROM de 32 KB (0x4000-0xBFFF).
import sys

rom = bytearray([0xFF] * 0x8000)
fim = 0
for linha in open(sys.argv[1]):
    linha = linha.strip()
    if not linha.startswith(":"):
        continue
    n, end, tipo = int(linha[1:3], 16), int(linha[3:7], 16), int(linha[7:9], 16)
    if tipo != 0:
        continue
    dados = bytes.fromhex(linha[9:9 + 2 * n])
    if end < 0x4000 or end + n > 0xC000:
        sys.exit(f"dados fora da ROM em {end:04X}")
    rom[end - 0x4000:end - 0x4000 + n] = dados
    fim = max(fim, end + n)
open(sys.argv[2], "wb").write(rom)
print(f"{sys.argv[2]}: {fim - 0x4000} bytes usados de 32768")
