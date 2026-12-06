# Decodifica ATAC-C.BMP (blocos getimage() CGA) e gera um PNG ampliado.
# Uso: python3 sprites.py ATAC-C.BMP saida.png
import sys
from PIL import Image
d=open(sys.argv[1],'rb').read()
pal=[(0,0,0),(85,255,85),(255,85,85),(255,255,85)]  # CGA paleta 0 alta intensidade (CGAC0)
sp=[];i=0
while i+4<=len(d):
    w=d[i]|d[i+1]<<8; h=d[i+2]|d[i+3]<<8; w+=1;h+=1
    bpr=(w*2+7)//8; data=d[i+4:i+4+bpr*h]
    im=Image.new('RGB',(w,h))
    for y in range(h):
        for x in range(w):
            b=data[y*bpr+x//4]; im.putpixel((x,y),pal[(b>>(6-2*(x%4)))&3])
    sp.append(im); i+=4+bpr*h+2
S=10; out=Image.new('RGB',(len(sp)*(16*S+20)+20,16*S+40),(40,40,40))
for k,im in enumerate(sp): out.paste(im.resize((16*S,16*S),Image.NEAREST),(20+k*(16*S+20),20))
out.save(sys.argv[2]); print(len(sp),'sprites')
