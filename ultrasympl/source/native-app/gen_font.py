# Génère font_data.h : atlas alpha de DejaVu Sans Bold (licence Bitstream Vera, libre) à plusieurs tailles.
from PIL import ImageFont
FONT='/usr/share/fonts/truetype/dejavu/DejaVuSans-Bold.ttf'
SIZES=[13,16,20,26,44]
cps=list(range(32,127))+[0xB7,0xD7,0x2014,0x2192,0x25C0,0x25B6,0x25B2,0x25BC,0x2195,0x2194,0x2212,0xE8,0xE9,0xE0,0x2022,0xF4,0xEA,0xE7,0xEE,0xF9,0xE2,0xFB,0xC9,0x2190,0x2191,0x2193,0x21C4,0x2026]
out=['// généré par gen_font.py — DejaVu Sans Bold (Bitstream Vera licence)','#pragma once','#include <stdint.h>',
     'struct FGlyph{uint32_t cp;uint32_t off;uint8_t w,h;int8_t bx,by;uint8_t adv;};']
blob=[];
for si,sz in enumerate(SIZES):
    f=ImageFont.truetype(FONT,sz); asc,desc=f.getmetrics()
    gl=[]
    for cp in cps:
        ch=chr(cp)
        try: bb=f.getbbox(ch,anchor='ls')
        except Exception: continue
        adv=int(round(f.getlength(ch)))
        w=bb[2]-bb[0]; h=bb[3]-bb[1]
        off=len(blob)
        if w>0 and h>0:
            from PIL import Image, ImageDraw
            im=Image.new('L',(w,h),0); ImageDraw.Draw(im).text((-bb[0],-bb[1]),ch,font=f,fill=255,anchor='ls')
            blob.extend(im.tobytes())
        gl.append((cp,off,w,h,bb[0],bb[1],adv))
    out.append(f'static const FGlyph FG{si}[]={{'+','.join('{%d,%d,%d,%d,%d,%d,%d}'%g for g in gl)+'};')
    out.append(f'static const int FN{si}={len(gl)}; static const int FASC{si}={asc}; static const int FLH{si}={asc+desc};')
out.append('static const int FSIZES=%d;'%len(SIZES))
out.append('static const FGlyph* const FGS[]={'+','.join(f'FG{i}' for i in range(len(SIZES)))+'};')
out.append('static const int FNS[]={'+','.join(f'FN{i}' for i in range(len(SIZES)))+'};')
out.append('static const int FASCS[]={'+','.join(f'FASC{i}' for i in range(len(SIZES)))+'};')
out.append('static const int FLHS[]={'+','.join(f'FLH{i}' for i in range(len(SIZES)))+'};')
out.append('static const uint8_t FBLOB[]={'+','.join(map(str,blob))+'};')
open('font_data.h','w').write('\n'.join(out)+'\n'); print(len(blob),'bytes')
