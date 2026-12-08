#!/usr/bin/env python3
"""Regenerate the menu glyphs from the supplied 182×261 reference.
Requires Pillow only for regeneration, not for the C build.
The grey pixels outside each glyph are made transparent; colored pixels
are kept exactly as supplied. The movable thumb is separated from its rail.
"""
from pathlib import Path
import re
from PIL import Image

root = Path(__file__).resolve().parent.parent
image = Image.open(root / 'resources/view-reference.png').convert('RGB')
assert image.size == (182, 261)
header = root / 'include/address_icon_pixels.h'
folder = re.search(r'static const unsigned char fallback_folder\[1024\]=\{.*?\};', header.read_text(), re.S).group(0)

def glyph(x, y, w, h, background):
    out = bytearray()
    for dy in range(h):
        for dx in range(w):
            r, g, b = image.getpixel((x + dx, y + dy))
            out.extend((0, 0, 0, 0) if (r, g, b) == background(x + dx) else (b, g, r, 255))
    return out

def lines(data):
    return '\n'.join('    ' + ','.join(map(str, data[i:i+32])) + ',' for i in range(0, len(data), 32))

with header.open('w') as f:
    f.write('/* BGRA view glyphs and slider thumb from the user-supplied reference. */\n#ifndef EXPLORER2_ADDRESS_ICON_PIXELS_H\n#define EXPLORER2_ADDRESS_ICON_PIXELS_H\n' + folder + '\nstatic const unsigned char view_pixels[8][1024]={\n')
    for y in (8, 48, 75, 119, 148, 178, 208, 237):
        f.write('{\n' + lines(glyph(44, y, 16, 16, lambda x: (240,240,240))) + '\n},\n')
    f.write('};\nstatic const unsigned char view_thumb_pixels[19*11*4]={\n')
    f.write(lines(glyph(8, 212, 19, 11, lambda x: image.getpixel((x,100)))))
    f.write('\n};\n#endif\n')
