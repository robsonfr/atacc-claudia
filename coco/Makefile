# ATAC-C para TRS-80 Color Computer - requer Node.js (asm80) e Python 3
ASM80 ?= npx --yes asm80@1.11.14

all: ATACC.BIN atacc.dsk atacc.cas atacc.wav

dados.asm: gera_dados.py ../original/ATAC-C.BMP fonte_cbios.bin
	python3 gera_dados.py ../original/ATAC-C.BMP fonte_cbios.bin dados.asm

atacc.hex: atacc.asm dados.asm
	$(ASM80) -m M6809 -t hex -o atacc.hex atacc.asm

ATACC.BIN atacc.dsk atacc.cas atacc.wav: atacc.hex empacota.py
	python3 empacota.py atacc.hex

clean:
	rm -f dados.asm atacc.hex atacc.lst ATACC.BIN atacc.dsk atacc.cas atacc.wav

.PHONY: all clean
