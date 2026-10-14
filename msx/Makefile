# ATAC-C para MSX 1 - requer SDCC 4.x e Python 3
CFLAGS = -mz80 --opt-code-size --std-sdcc99

atacc.rom: atacc.ihx ihx2rom.py
	python3 ihx2rom.py atacc.ihx atacc.rom

atacc.ihx: crt0.rel atacc.rel pixel.rel
	sdcc -mz80 --no-std-crt0 --code-loc 0x4010 --data-loc 0xC000 -o atacc.ihx crt0.rel atacc.rel pixel.rel

crt0.rel: crt0.s
	sdasz80 -o crt0.rel crt0.s

pixel.rel: pixel.s
	sdasz80 -o pixel.rel pixel.s

atacc.rel: atacc.c tabelas.h
	sdcc $(CFLAGS) -c atacc.c

tabelas.h: gera_tabelas.py ../original/ATAC-C.BMP
	python3 gera_tabelas.py ../original/ATAC-C.BMP tabelas.h

clean:
	rm -f *.rel *.ihx *.lk *.map *.noi *.asm *.lst *.sym tabelas.h atacc.rom

.PHONY: clean
