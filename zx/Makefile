# ATAC-C para ZX Spectrum 128 - requer SDCC 4.x e Python 3
# (tape2wav, do fuse-emulator-utils, para gerar o atacc.wav)
CFLAGS = -mz80 --opt-code-size --std-sdcc99

all: atacc.tap atacc.wav

atacc.tap: atacc.ihx mktap.py
	python3 mktap.py atacc.ihx atacc.tap

atacc.wav: atacc.tap
	tape2wav -r 22050 atacc.tap atacc.wav

atacc.ihx: crt0.rel atacc.rel
	sdcc -mz80 --no-std-crt0 --code-loc 0x8003 --data-loc 0xC000 -o atacc.ihx crt0.rel atacc.rel

crt0.rel: crt0.s
	sdasz80 -o crt0.rel crt0.s

atacc.rel: atacc.c dados.h
	sdcc $(CFLAGS) -c atacc.c

dados.h: gera_dados.py ../original/ATAC-C.BMP ../coco/fonte_cbios.bin
	python3 gera_dados.py ../original/ATAC-C.BMP ../coco/fonte_cbios.bin dados.h

clean:
	rm -f *.rel *.ihx *.lk *.map *.noi *.asm *.lst *.sym dados.h atacc.tap atacc.wav

.PHONY: all clean
