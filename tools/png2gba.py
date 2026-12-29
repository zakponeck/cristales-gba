#!/usr/bin/env python3
"""Convierte un PNG a un sprite indexado C para Cristales del Cielo GBA.

Uso:
  python3 tools/png2gba.py entrada.png NOMBRE > sprite.h

El color transparente (alfa < 128) queda como indice 0. El resto se
cuantiza a maximo 15 colores RGB555. El resultado define:
  static const u8 NOMBRE_PX[w*h]; static const u16 NOMBRE_PAL[16];
  static const Sprite NOMBRE = {w,h,NOMBRE_PX,NOMBRE_PAL};
"""
import sys
from PIL import Image


def rgb555(r, g, b):
    return (r >> 3) | ((g >> 3) << 5) | ((b >> 3) << 10)


def convert(im, name):
    im = im.convert('RGBA')
    w, h = im.size
    # Cuantizar solo pixeles opacos a 15 colores.
    opaque = Image.new('RGB', (w, h), (0, 0, 0))
    alpha = []
    for i, (r, g, b, a) in enumerate(im.getdata()):
        alpha.append(a)
        if a >= 128:
            opaque.putpixel((i % w, i // w), (r, g, b))
    q = opaque.quantize(colors=15, method=Image.MEDIANCUT)
    pal_rgb = (q.getpalette() + [0] * 45)[:45]
    palette = [0] + [rgb555(pal_rgb[i], pal_rgb[i+1], pal_rgb[i+2])
                     for i in range(0, 45, 3)]
    px = [0 if a < 128 else q.getpixel((i % w, i // w)) + 1
          for i, a in enumerate(alpha)]
    lines = [f'static const u8 {name}_PX[{w*h}]={{']
    for y in range(h):
        lines.append(','.join(str(v) for v in px[y*w:(y+1)*w]) + ',')
    lines.append('};')
    lines.append(f'static const u16 {name}_PAL[16]={{' +
                 ','.join(str(v) for v in palette) + '};')
    lines.append(f'static const Sprite {name}={{{w},{h},{name}_PX,{name}_PAL}};')
    return '\n'.join(lines), px, palette


if __name__ == '__main__':
    if len(sys.argv) != 3:
        print(__doc__)
        sys.exit(2)
    print(convert(Image.open(sys.argv[1]), sys.argv[2].upper())[0])
