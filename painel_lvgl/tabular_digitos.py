import re,sys
for n in ("fnt_num80","fnt_num64","fnt_num48","fnt_num40"):
    p=f"fonts/{n}.c"; s=open(p).read()
    m=re.search(r"glyph_dsc\[\] = \{(.*?)\n\};",s,re.S)
    rows=m.group(1).split("\n")
    g=[(i,r) for i,r in enumerate(rows) if "bitmap_index" in r]
    # ids: 0 reserved,1 '-',2 '.',3..12 digits
    digs=g[3:13]
    adv=max(int(re.search(r"adv_w = (\d+)",r).group(1)) for _,r in digs)
    for i,r in digs:
        bw=int(re.search(r"box_w = (\d+)",r).group(1))
        ofs=round((adv/16-bw)/2)
        r=re.sub(r"adv_w = \d+",f"adv_w = {adv}",r)
        r=re.sub(r"ofs_x = -?\d+",f"ofs_x = {ofs}",r)
        rows[i]=r
    s=s[:m.start(1)]+"\n".join(rows)+s[m.end(1):]
    s=s.replace(".kern_dsc = &kern_pairs",".kern_dsc = NULL").replace(".kern_scale = 16,",".kern_scale = 0,")
    open(p,"w").write(s); print(n,"adv",adv)
