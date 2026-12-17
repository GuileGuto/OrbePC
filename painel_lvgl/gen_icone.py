# Gera ico_termometro.c (LV_IMG_CF_ALPHA_8BIT, 20x22) com cairo.
import cairo, math
W,H=20,22
s=cairo.ImageSurface(cairo.FORMAT_A8,W,H); c=cairo.Context(s)
c.set_antialias(cairo.ANTIALIAS_BEST)
c.set_source_rgba(0,0,0,1)
def tube(x0,x1,y0,y1,r):
    c.new_path(); c.arc(x0+r,y0+r,r,math.pi,1.5*math.pi); c.arc(x1-r,y0+r,r,1.5*math.pi,2*math.pi)
    c.line_to(x1,y1); c.line_to(x0,y1); c.close_path()
tube(6.2,13.8,0.8,16,3.8); c.fill()
c.new_path(); c.arc(10,16.6,5.4,0,2*math.pi); c.fill()
c.set_operator(cairo.OPERATOR_CLEAR)
tube(8.2,11.8,2.6,16,1.8); c.fill()
c.new_path(); c.arc(10,16.6,3.5,0,2*math.pi); c.fill()
c.set_operator(cairo.OPERATOR_OVER)
c.new_path(); c.arc(10,16.6,2.3,0,2*math.pi); c.fill()
c.rectangle(9.1,8,1.8,8); c.fill()
s.flush(); d=bytes(s.get_data()); st=s.get_stride()
rows=[d[y*st:y*st+W] for y in range(H)]
flat=b"".join(rows)
out=["#include \"lvgl.h\"","","static const uint8_t ico_termometro_map[] = {"]
for i in range(0,len(flat),20):
    out.append("  "+", ".join("0x%02x"%b for b in flat[i:i+20])+",")
out+=["};","","const lv_img_dsc_t ico_termometro = {",
"  .header.cf = LV_IMG_CF_ALPHA_8BIT,","  .header.always_zero = 0,","  .header.reserved = 0,",
f"  .header.w = {W},",f"  .header.h = {H},",f"  .data_size = {W*H},","  .data = ico_termometro_map,","};",""]
open("fonts/ico_termometro.c","w").write("\n".join(out))
for r in rows: print("".join(" .:oO#"[min(5,b//43)] for b in r))
