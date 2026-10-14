# Le o cabecalho MZ de um EXE do DOS e extrai a imagem carregavel.
# Uso: python3 mz.py OURGAME.EXE imagem.bin
import struct,sys,collections
d=open(sys.argv[1],'rb').read()
h=struct.unpack('<14H',d[:28])
lastp,pages,nrel,hdr,minal,maxal,ss,sp,ck,ip,cs,lfarlc=h[1:13]
size=(pages-1)*512+lastp if lastp else pages*512
img=d[hdr*16:size]
rel=[struct.unpack('<HH',d[lfarlc+4*i:lfarlc+4*i+4]) for i in range(nrel)]
print('img',len(img),'ss:sp',hex(ss),hex(sp),'cs:ip',hex(cs),hex(ip))
segs=collections.Counter()
for o,s in rel:
    a=s*16+o; segs[struct.unpack('<H',img[a:a+2])[0]]+=1
for s,c in sorted(segs.items()): print(hex(s),hex(s*16),c)
open(sys.argv[2],'wb').write(img)
