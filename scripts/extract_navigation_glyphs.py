#!/usr/bin/env python3
"""Extract the circular navigation artwork from the supplied 63x34 screenshot.
Keep the interior pixels; remove the surrounding blue/black rectangular UI.
The missing directions and interaction states are derived from these glyphs.
Pillow is required only for regeneration, not building the executable.
"""
from pathlib import Path
from PIL import Image, ImageOps

root = Path(__file__).resolve().parent.parent
source = Image.open(root / 'resources/navigation-reference.png').convert('RGB')
assert source.size == (63, 34)
size = 25

def extract(left):
    im = source.crop((left, 7, left + size, 7 + size)).convert('RGBA')
    # 8x8 supersampled disk; remove the screenshot's rectangular surround.
    for y in range(size):
        for x in range(size):
            hits = sum((x+(i+.5)/8-12.5)**2+(y+(j+.5)/8-12.5)**2 <= 12.45**2
                       for i in range(8) for j in range(8))
            r,g,b,_ = im.getpixel((x,y))
            im.putpixel((x,y),(r,g,b,round(255*hits/64)))
    return im

back = extract(3)
disabled_forward = extract(31)
forward = ImageOps.mirror(back)
disabled_back = ImageOps.mirror(disabled_forward)
up = back.transpose(Image.Transpose.ROTATE_270)
disabled_up = disabled_back.transpose(Image.Transpose.ROTATE_270)

def tone(im, hot):
    result=im.copy()
    for y in range(size):
        for x in range(size):
            r,g,b,a=im.getpixel((x,y))
            vals = [round(v+(255-v)*.14) if hot else round(v*.78) for v in (r,g,b)]
            result.putpixel((x,y),(*vals,a))
    return result

def bytes_bgra(im):
    return bytes(c for y in range(size) for x in range(size) for r,g,b,a in (im.getpixel((x,y)),) for c in (b,g,r,a))

states=[]
for normal, disabled in ((back,disabled_back),(forward,disabled_forward),(up,disabled_up)):
    states.append((normal,disabled,tone(normal,True),tone(normal,False)))
with (root/'include/navigation_icon_pixels.h').open('w') as f:
    f.write('/* Screenshot-derived BGRA circular navigation artwork. */\n#ifndef EXPLORER2_NAVIGATION_ICON_PIXELS_H\n#define EXPLORER2_NAVIGATION_ICON_PIXELS_H\n#define NAV_ICON_SIZE 25\nstatic const unsigned char navigation_pixels[3][4][NAV_ICON_SIZE*NAV_ICON_SIZE*4]={\n')
    for group in states:
        f.write('{\n')
        for im in group:
            data=bytes_bgra(im)
            f.write('{\n'+'\n'.join('    '+','.join(map(str,data[i:i+32]))+',' for i in range(0,len(data),32))+'\n},\n')
        f.write('},\n')
    f.write('};\n#endif\n')
# Test transformations and unchanged reference interior.
assert forward == ImageOps.mirror(back)
assert up == back.transpose(Image.Transpose.ROTATE_270)
for im in (back,disabled_forward):
    assert im.getpixel((0,0))[3] == 0 and im.getpixel((12,12))[3] == 255
for im, left in ((back,3),(disabled_forward,31)):
    for y in range(size):
        for x in range(size):
            if (x-12)**2+(y-12)**2 <= 11**2:
                assert im.getpixel((x,y)) == (*source.getpixel((left+x,7+y)),255)
print('Reference navigation glyphs: interior pixels, transparent corners, mirror and rotation verified.')
