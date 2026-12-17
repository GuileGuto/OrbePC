import sys,glob,os
from PIL import Image, ImageDraw
out=sys.argv[1]; names=sorted(glob.glob(out+"/*.rgb565"))
order=["splash","varredura","c_normal","c_alerta","c_semdado","b_normal","b_aviso","b_cheio"]
ims=[]
for n in order:
    d=open(f"{out}/{n}.rgb565","rb").read()
    im=Image.new("RGB",(240,240))
    px=im.load()
    for i in range(240*240):
        v=d[2*i]|(d[2*i+1]<<8)
        r=((v>>11)&31)*255//31; g=((v>>5)&63)*255//63; b=(v&31)*255//31
        px[i%240,i//240]=(r,g,b)
    mask=Image.new("L",(240,240),0); ImageDraw.Draw(mask).ellipse((0,0,239,239),fill=255)
    bg=Image.new("RGB",(240,240),(40,40,40)); bg.paste(im,mask=mask)
    bg.save(f"{out}/{n}.png"); ims.append(bg)
W=Image.new("RGB",(3*250+10,3*250+10),(40,40,40))
for i,im in enumerate(ims): W.paste(im,(10+(i%3)*250,10+(i//3)*250))
W.save(f"{out}/montagem.png")
