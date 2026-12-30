#!/usr/bin/env python3
"""Genera el contenido 'comercial' de Cristales del Cielo v2.0.0:

- 13 fondos pintados de pantalla completa 240x160 (RGB555) en assets/bg/*.png
  y empaquetados en src/media.bin (titulo, batalla por zona, cafe, pasarela).
- 8 temas musicales PCM muestreados (DirectSound, 16384 Hz, 8 bits con signo)
  sintetizados nota a nota: melodia + arpegio + pad de acordes + bajo +
  bateria (bombo/caja/charles), cada uno con su escala, tempo y progresion.
- src/media.h con offsets/longitudes para main.c.

Uso: python3 tools/make_media.py   (necesita pillow + numpy)
Todo el arte y la musica son originales, generados por este script.
"""
import math, os, random
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

ROOT = os.path.join(os.path.dirname(__file__), '..')
BGDIR = os.path.join(ROOT, 'assets', 'bg')
W, H = 240, 160
SR = 16384


def lerp(a, b, t):
    return tuple(int(a[i] + (b[i] - a[i]) * t) for i in range(3))


def vgrad(top, mid, bot, horizon=0.62):
    im = Image.new('RGB', (W, H))
    px = im.load()
    for y in range(H):
        t = y / (H - 1)
        c = lerp(top, mid, t / horizon) if t < horizon else lerp(mid, bot, (t - horizon) / (1 - horizon))
        for x in range(W):
            px[x, y] = c
    return im


def grain(im, amt=7, seed=1):
    rng = np.random.default_rng(seed)
    a = np.asarray(im).astype(np.int16)
    a += rng.integers(-amt, amt + 1, a.shape[:2])[..., None]
    return Image.fromarray(np.clip(a, 0, 255).astype(np.uint8))


def glow(im, cx, cy, r, color, strength=0.55):
    ov = Image.new('RGB', (W, H), (0, 0, 0))
    d = ImageDraw.Draw(ov)
    d.ellipse([cx - r, cy - r, cx + r, cy + r], fill=color)
    ov = ov.filter(ImageFilter.GaussianBlur(r * 0.55))
    return Image.blend(im, Image.fromarray(
        np.clip(np.asarray(im).astype(np.int16) + np.asarray(ov).astype(np.int16), 0, 255).astype(np.uint8)), strength)


def stars(d, n, seed, ymax=90, col=(255, 255, 240)):
    r = random.Random(seed)
    for _ in range(n):
        x, y = r.randrange(W), r.randrange(ymax)
        d.point((x, y), fill=col)
        if r.random() < 0.18:
            d.point([(x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)], fill=(200, 215, 255))


def crystal(d, cx, base, h, w, col, light):
    d.polygon([(cx, base - h), (cx + w, base), (cx - w, base)], fill=col)
    d.polygon([(cx, base - h), (cx + w // 2, base), (cx, base)], fill=light)
    d.line([cx, base - h, cx - w // 2, base], fill=(255, 255, 255))


def ridge(d, base, amp, col, seed, snow=None):
    r = random.Random(seed)
    pts = [(-10, H)]
    x = -10
    peaks = []
    while x < W + 20:
        px_ = x + r.randrange(18, 42)
        py_ = base - r.randrange(amp // 2, amp)
        pts.append((px_, py_)); peaks.append((px_, py_))
        x = px_ + r.randrange(14, 34)
        pts.append((x, base - r.randrange(0, amp // 3)))
    pts.append((W + 10, H))
    d.polygon(pts, fill=col)
    if snow:
        for (px_, py_) in peaks:
            d.polygon([(px_ - 7, py_ + 9), (px_, py_), (px_ + 7, py_ + 9),
                       (px_ + 3, py_ + 6), (px_, py_ + 10), (px_ - 3, py_ + 6)], fill=snow)


def pines(d, base, col, seed, n=14, hmax=34):
    r = random.Random(seed)
    for _ in range(n):
        x = r.randrange(-6, W)
        h = r.randrange(hmax // 2, hmax)
        y = base + r.randrange(0, 14)
        d.rectangle([x - 1, y - 4, x + 1, y], fill=(60, 40, 30))
        for k in range(3):
            ww = (h // 3) * (3 - k) // 2 + 3
            yy = y - 4 - k * (h // 3)
            d.polygon([(x - ww, yy), (x + ww, yy), (x, yy - h // 2)], fill=col)


def ground_detail(d, y0, cols, seed, n=260):
    r = random.Random(seed)
    for _ in range(n):
        x, y = r.randrange(W), r.randrange(y0, H)
        c = cols[r.randrange(len(cols))]
        d.line([x, y, x + r.randrange(-2, 3), y - r.randrange(1, 4)], fill=c)


def flowers(d, y0, seed, n=60):
    r = random.Random(seed)
    cols = [(250, 110, 150), (255, 220, 90), (255, 255, 255), (150, 170, 255), (255, 150, 90)]
    for _ in range(n):
        x, y = r.randrange(W), r.randrange(y0, H - 2)
        c = cols[r.randrange(len(cols))]
        d.point([(x, y), (x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)], fill=c)
        d.point((x, y), fill=(255, 240, 150))


def clouds(d, seed, col, n=7, ymax=56):
    r = random.Random(seed)
    for _ in range(n):
        x, y = r.randrange(-20, W), r.randrange(4, ymax)
        w = r.randrange(26, 62)
        for k in range(4):
            d.ellipse([x + k * w // 4, y - (k % 2) * 4, x + k * w // 4 + w // 2, y + 9], fill=col)


# ---------------------------------------------------------------- fondos
def bg_title():
    im = vgrad((24, 18, 74), (122, 52, 128), (250, 140, 90), 0.72)
    d = ImageDraw.Draw(im)
    stars(d, 130, 11, 84)
    im = glow(im, 178, 96, 46, (255, 170, 90), 0.5); d = ImageDraw.Draw(im)
    d.ellipse([160, 78, 196, 114], fill=(255, 214, 140))
    d.ellipse([164, 82, 192, 110], fill=(255, 236, 180))
    clouds(d, 12, (96, 60, 130), 6, 70)
    # isla flotante con pueblo y cristales
    d.polygon([(38, 118), (202, 118), (164, 152), (84, 152)], fill=(74, 52, 66))
    d.polygon([(38, 118), (202, 118), (188, 130), (56, 130)], fill=(96, 66, 78))
    d.ellipse([30, 106, 210, 126], fill=(52, 130, 84))
    d.ellipse([38, 108, 202, 122], fill=(74, 168, 102))
    for (x, c) in [(66, (216, 64, 64)), (96, (72, 112, 216)), (128, (80, 168, 100)), (156, (216, 64, 64))]:
        d.rectangle([x, 96, x + 20, 112], fill=(244, 236, 212))
        d.polygon([(x - 3, 97), (x + 10, 86), (x + 23, 97)], fill=c)
        d.rectangle([x + 4, 101, x + 8, 106], fill=(255, 226, 140))
        d.rectangle([x + 12, 101, x + 16, 106], fill=(255, 226, 140))
    for (cx, h, w) in [(52, 44, 10), (188, 52, 12), (120, 62, 13), (84, 30, 7), (158, 34, 8)]:
        crystal(d, cx, 112, h, w, (64, 190, 230), (170, 242, 255))
    clouds(d, 13, (70, 44, 104), 5, 150)
    return grain(im, 5, 21)


def bg_campo():
    im = vgrad((86, 168, 250), (168, 224, 252), (120, 205, 110), 0.58)
    d = ImageDraw.Draw(im)
    im = glow(im, 204, 30, 34, (255, 240, 170), 0.45); d = ImageDraw.Draw(im)
    d.ellipse([190, 16, 218, 44], fill=(255, 246, 190))
    clouds(d, 22, (255, 255, 255), 8, 48)
    ridge(d, 96, 44, (110, 150, 190), 23, snow=(245, 250, 255))
    ridge(d, 108, 30, (74, 150, 110), 24)
    d.rectangle([0, 104, W, H], fill=(96, 196, 92))
    for y in range(104, H, 8):
        d.rectangle([0, y, W, y + 3], fill=(84, 182, 82))
    pines(d, 116, (40, 120, 70), 25, 10, 30)
    ground_detail(d, 108, [(60, 160, 70), (140, 226, 120), (76, 178, 84)], 26, 340)
    flowers(d, 116, 27, 70)
    for (cx, h, w) in [(26, 26, 6), (216, 32, 8)]:
        crystal(d, cx, 122, h, w, (90, 215, 240), (190, 248, 255))
    return grain(im, 6, 28)


def bg_cueva():
    im = vgrad((10, 10, 34), (26, 24, 58), (16, 14, 36), 0.6)
    d = ImageDraw.Draw(im)
    r = random.Random(31)
    for _ in range(46):  # estalactitas
        x, h, w = r.randrange(W), r.randrange(14, 52), r.randrange(4, 11)
        d.polygon([(x - w, 0), (x + w, 0), (x, h)], fill=(52, 52, 86))
        d.line([x, 0, x, h], fill=(86, 86, 128))
    ridge(d, 118, 40, (34, 34, 64), 32)
    d.rectangle([0, 112, W, H], fill=(40, 40, 70))
    for _ in range(30):
        x, y = r.randrange(W), r.randrange(114, H)
        d.ellipse([x, y, x + r.randrange(8, 26), y + 4], fill=(54, 54, 92))
    for (cx, h, w, c) in [(24, 48, 11, (90, 225, 250)), (58, 30, 7, (200, 120, 255)),
                          (196, 54, 12, (90, 225, 250)), (222, 34, 8, (120, 255, 200)),
                          (120, 26, 6, (255, 170, 220))]:
        im = glow(im, cx, 124 - h // 2, h // 2 + 8, tuple(v // 3 for v in c), 0.5)
        d = ImageDraw.Draw(im)
        crystal(d, cx, 126, h, w, c, (230, 252, 255))
    stars(d, 70, 33, 120, (170, 230, 255))
    return grain(im, 6, 34)


def bg_bosque():
    im = vgrad((44, 96, 120), (96, 170, 140), (40, 110, 66), 0.55)
    d = ImageDraw.Draw(im)
    im = glow(im, 120, 44, 52, (220, 255, 190), 0.4); d = ImageDraw.Draw(im)
    for x in range(-20, W, 34):  # rayos de luz
        d.polygon([(x, 0), (x + 12, 0), (x + 44, 130), (x + 26, 130)], fill=(150, 220, 170))
    ridge(d, 104, 34, (36, 110, 76), 41)
    d.rectangle([0, 104, W, H], fill=(46, 130, 74))
    pines(d, 112, (22, 84, 52), 42, 20, 46)
    pines(d, 132, (16, 66, 42), 43, 12, 54)
    ground_detail(d, 110, [(30, 110, 60), (90, 190, 110), (200, 255, 170)], 44, 320)
    flowers(d, 122, 45, 44)
    stars(d, 40, 46, 130, (255, 255, 190))  # luciernagas
    return grain(im, 6, 47)


def bg_torre():
    im = vgrad((16, 12, 48), (62, 36, 96), (30, 22, 60), 0.6)
    d = ImageDraw.Draw(im)
    stars(d, 150, 51, 96)
    im = glow(im, 196, 34, 30, (210, 220, 255), 0.45); d = ImageDraw.Draw(im)
    d.ellipse([182, 20, 210, 48], fill=(238, 242, 255))
    d.ellipse([176, 16, 202, 44], fill=(40, 30, 84))
    clouds(d, 52, (52, 40, 92), 7, 66)
    ridge(d, 116, 38, (36, 30, 70), 53)
    # torre central
    d.rectangle([102, 34, 138, 132], fill=(74, 70, 110))
    d.rectangle([102, 34, 112, 132], fill=(96, 92, 136))
    for y in range(42, 130, 12):
        d.line([102, y, 138, y], fill=(52, 50, 84))
    d.polygon([(96, 36), (120, 8), (144, 36)], fill=(150, 50, 90))
    crystal(d, 120, 16, 16, 5, (220, 110, 255), (250, 220, 255))
    for (x, y) in [(112, 52), (124, 66), (112, 84), (124, 100)]:
        d.rectangle([x, y, x + 6, y + 9], fill=(255, 220, 130))
        d.line([x + 3, y, x + 3, y + 9], fill=(90, 70, 40))
    d.rectangle([0, 118, W, H], fill=(34, 30, 62))
    pines(d, 128, (20, 26, 54), 54, 16, 40)
    return grain(im, 6, 55)


def bg_desierto():
    im = vgrad((250, 170, 90), (252, 210, 130), (240, 190, 110), 0.52)
    d = ImageDraw.Draw(im)
    im = glow(im, 52, 34, 38, (255, 240, 180), 0.55); d = ImageDraw.Draw(im)
    d.ellipse([34, 16, 70, 52], fill=(255, 248, 205))
    clouds(d, 61, (255, 232, 200), 4, 40)
    for (base, col, seed) in [(96, (238, 186, 104), 62), (112, (246, 202, 122), 63), (132, (250, 216, 144), 64)]:
        r = random.Random(seed)
        pts = [(-10, H)]
        for x in range(-10, W + 30, 30):
            pts.append((x, base - int(16 * abs(math.sin(x / 47.0 + seed))) - r.randrange(0, 6)))
        pts.append((W + 10, H))
        d.polygon(pts, fill=col)
        for x in range(0, W, 26):
            y = base + 8 + int(6 * math.sin(x / 30.0 + seed))
            d.arc([x, y, x + 22, y + 8], 200, 340, fill=(232, 180, 100))
    # piramide y cactus
    d.polygon([(176, 104), (204, 62), (232, 104)], fill=(232, 190, 120))
    d.polygon([(204, 62), (232, 104), (204, 104)], fill=(214, 168, 98))
    for x in (22, 206):
        d.rectangle([x, 108, x + 6, 134], fill=(52, 150, 84))
        d.rectangle([x - 7, 114, x, 120], fill=(52, 150, 84)); d.rectangle([x - 7, 108, x - 2, 118], fill=(52, 150, 84))
        d.rectangle([x + 6, 118, x + 13, 124], fill=(52, 150, 84)); d.rectangle([x + 8, 112, x + 13, 122], fill=(52, 150, 84))
    ground_detail(d, 122, [(226, 176, 96), (255, 236, 180)], 65, 200)
    return grain(im, 6, 66)


def bg_lago():
    im = vgrad((10, 16, 58), (36, 52, 120), (18, 40, 92), 0.5)
    d = ImageDraw.Draw(im)
    stars(d, 170, 71, 80)
    im = glow(im, 120, 38, 40, (200, 225, 255), 0.5); d = ImageDraw.Draw(im)
    d.ellipse([102, 20, 138, 56], fill=(242, 248, 255))
    for (x, y, r) in [(114, 32, 4), (126, 42, 3), (118, 46, 2)]:
        d.ellipse([x - r, y - r, x + r, y + r], fill=(214, 226, 244))
    ridge(d, 92, 36, (30, 44, 92), 72)
    pines(d, 100, (18, 40, 66), 73, 16, 36)
    d.rectangle([0, 94, W, H], fill=(22, 62, 128))
    r = random.Random(74)
    for _ in range(130):  # reflejo de la luna y brillos
        y = r.randrange(96, H)
        spread = 6 + (y - 94)
        x = 120 + r.randrange(-spread, spread)
        d.line([x, y, x + r.randrange(4, 16), y], fill=(190, 225, 255) if r.random() < 0.7 else (120, 180, 240))
    for _ in range(50):
        x, y = r.randrange(W), r.randrange(96, H)
        d.line([x, y, x + r.randrange(3, 9), y], fill=(70, 130, 200))
    for (cx, h, w) in [(18, 34, 8), (224, 40, 9)]:
        crystal(d, cx, 108, h, w, (150, 220, 255), (235, 252, 255))
    return grain(im, 5, 75)


def bg_volcan():
    im = vgrad((40, 12, 30), (110, 32, 40), (60, 20, 26), 0.55)
    d = ImageDraw.Draw(im)
    stars(d, 60, 81, 60, (255, 210, 180))
    clouds(d, 82, (70, 34, 44), 8, 44)
    d.polygon([(52, 124), (120, 30), (188, 124)], fill=(74, 44, 52))
    d.polygon([(120, 30), (188, 124), (120, 124)], fill=(58, 34, 44))
    d.polygon([(104, 52), (120, 30), (136, 52), (128, 60), (120, 54), (112, 60)], fill=(255, 120, 50))
    im = glow(im, 120, 44, 30, (255, 110, 40), 0.55); d = ImageDraw.Draw(im)
    for x0 in (112, 120, 128):  # rios de lava
        pts = [(x0, 56)]
        for y in range(66, 126, 10):
            pts.append((x0 + int(14 * math.sin(y / 18.0 + x0)), y))
        d.line(pts, fill=(255, 140, 40), width=4)
        d.line(pts, fill=(255, 210, 90), width=2)
    ridge(d, 126, 26, (48, 28, 36), 83)
    d.rectangle([0, 120, W, H], fill=(52, 30, 34))
    r = random.Random(84)
    for _ in range(90):  # brasas
        x, y = r.randrange(W), r.randrange(20, H)
        d.point((x, y), fill=(255, 170, 70) if r.random() < 0.6 else (255, 220, 130))
    for _ in range(24):
        x, y = r.randrange(W), r.randrange(122, H)
        d.line([x, y, x + r.randrange(6, 20), y], fill=(255, 110, 40))
    return grain(im, 7, 85)


def bg_niebla():
    im = vgrad((52, 62, 88), (110, 122, 150), (70, 82, 108), 0.55)
    d = ImageDraw.Draw(im)
    im = glow(im, 186, 36, 34, (220, 230, 245), 0.45); d = ImageDraw.Draw(im)
    d.ellipse([172, 22, 200, 50], fill=(232, 240, 250))
    # ruinas: columnas rotas y arco
    for (x, h) in [(18, 66), (52, 44), (160, 58), (196, 76), (222, 40)]:
        d.rectangle([x, 118 - h, x + 13, 118], fill=(128, 134, 156))
        d.rectangle([x, 118 - h, x + 4, 118], fill=(158, 164, 186))
        d.rectangle([x - 2, 114 - h, x + 15, 120 - h], fill=(104, 110, 134))
        for y in range(124 - h, 116, 10):
            d.line([x, y, x + 13, y], fill=(100, 106, 130))
    d.rectangle([84, 52, 156, 64], fill=(118, 124, 148))
    d.rectangle([88, 64, 100, 118], fill=(128, 134, 156))
    d.rectangle([140, 64, 152, 118], fill=(128, 134, 156))
    crystal(d, 120, 118, 40, 9, (170, 200, 235), (240, 250, 255))
    d.rectangle([0, 112, W, H], fill=(62, 74, 98))
    ground_detail(d, 116, [(84, 98, 124), (120, 134, 160)], 91, 180)
    for band in range(6):  # bancos de niebla
        y = 58 + band * 16
        ov = Image.new('RGB', (W, H), (0, 0, 0))
        od = ImageDraw.Draw(ov)
        for x in range(-30, W, 46):
            od.ellipse([x + (band % 2) * 22, y, x + 74, y + 15], fill=(70, 78, 96))
        ov = ov.filter(ImageFilter.GaussianBlur(7))
        im = Image.fromarray(np.clip(np.asarray(im).astype(np.int16) +
                                     np.asarray(ov).astype(np.int16), 0, 255).astype(np.uint8))
    return grain(im, 5, 92)


def bg_castillo():
    im = vgrad((70, 110, 210), (150, 190, 245), (210, 225, 250), 0.6)
    d = ImageDraw.Draw(im)
    stars(d, 50, 101, 60)
    clouds(d, 102, (255, 255, 255), 10, 120)
    # castillo sobre isla flotante
    d.polygon([(64, 122), (176, 122), (146, 154), (96, 154)], fill=(96, 84, 120))
    d.ellipse([56, 112, 184, 130], fill=(110, 180, 130))
    for (x, h, c) in [(76, 58, (90, 120, 230)), (106, 78, (200, 70, 110)), (140, 58, (90, 120, 230))]:
        d.rectangle([x, 118 - h, x + 24, 118], fill=(226, 230, 245))
        d.rectangle([x, 118 - h, x + 7, 118], fill=(246, 248, 255))
        d.polygon([(x - 4, 120 - h), (x + 12, 96 - h), (x + 28, 120 - h)], fill=c)
        d.line([x + 12, 96 - h, x + 12, 86 - h], fill=(80, 70, 60))
        d.polygon([(x + 12, 86 - h), (x + 24, 90 - h), (x + 12, 94 - h)], fill=(250, 200, 70))
        for y in range(126 - h, 112, 14):
            d.rectangle([x + 9, y, x + 15, y + 8], fill=(255, 224, 140))
    d.rectangle([88, 92, 152, 118], fill=(214, 220, 240))
    d.rectangle([112, 100, 128, 118], fill=(90, 70, 110))
    crystal(d, 120, 92, 30, 8, (160, 225, 255), (240, 252, 255))
    clouds(d, 103, (240, 246, 255), 6, 150)
    return grain(im, 5, 104)


def bg_santuario():
    im = vgrad((18, 10, 52), (70, 34, 110), (36, 20, 76), 0.58)
    d = ImageDraw.Draw(im)
    stars(d, 200, 111, 100)
    im = glow(im, 120, 58, 56, (150, 110, 255), 0.5); d = ImageDraw.Draw(im)
    for i in range(12):  # rayos
        a = i * math.pi / 6
        d.line([120 + 26 * math.cos(a), 58 + 26 * math.sin(a),
                120 + 74 * math.cos(a), 58 + 74 * math.sin(a)], fill=(150, 120, 230), width=3)
    crystal(d, 120, 108, 86, 24, (120, 200, 255), (225, 248, 255))
    for (cx, h, w, c) in [(52, 52, 12, (230, 130, 255)), (188, 56, 13, (255, 180, 220)),
                          (82, 34, 8, (150, 255, 220)), (160, 36, 9, (255, 220, 130))]:
        crystal(d, cx, 124, h, w, c, (255, 248, 255))
    d.rectangle([0, 118, W, H], fill=(44, 30, 84))
    for x in range(0, W, 24):
        d.polygon([(x, H), (x + 12, 124), (x + 24, H)], fill=(58, 42, 104))
    stars(d, 60, 112, 150, (255, 240, 200))
    return grain(im, 5, 113)


def bg_cafe():
    im = vgrad((96, 58, 40), (140, 92, 58), (90, 58, 38), 0.7)
    d = ImageDraw.Draw(im)
    for x in range(0, W, 30):  # pared de tablones
        d.line([x, 0, x, 108], fill=(116, 72, 46))
    d.rectangle([0, 104, W, H], fill=(120, 78, 48))
    for y in range(104, H, 9):
        d.line([0, y, W, y], fill=(96, 60, 36))
    # ventana con atardecer
    d.rectangle([88, 14, 152, 78], fill=(70, 44, 30))
    d.rectangle([92, 18, 148, 74], fill=(250, 170, 110))
    d.ellipse([108, 40, 132, 64], fill=(255, 226, 160))
    ridge(d, 76, 16, (150, 84, 84), 121)
    d.line([120, 18, 120, 74], fill=(70, 44, 30), width=3)
    d.line([92, 46, 148, 46], fill=(70, 44, 30), width=3)
    # estanteria con tazas y frascos
    for (sx, sy) in [(8, 30), (8, 58), (176, 30), (176, 58)]:
        d.rectangle([sx, sy + 16, sx + 56, sy + 20], fill=(80, 50, 32))
        r = random.Random(sx + sy)
        for k in range(6):
            x = sx + 4 + k * 9
            c = [(240, 240, 235), (250, 150, 170), (150, 210, 250), (250, 220, 130)][r.randrange(4)]
            d.rectangle([x, sy + 6, x + 6, sy + 16], fill=c)
            d.rectangle([x + 1, sy + 2, x + 5, sy + 6], fill=(120, 80, 50))
    # lamparas colgantes
    for x in (44, 120, 196):
        d.line([x, 0, x, 16], fill=(50, 36, 26), width=2)
        d.polygon([(x - 13, 30), (x + 13, 30), (x + 6, 16), (x - 6, 16)], fill=(250, 190, 90))
        im = glow(im, x, 34, 22, (255, 190, 100), 0.35); d = ImageDraw.Draw(im)
    # mesas con tazas y vapor
    for x in (26, 104, 182):
        d.ellipse([x, 118, x + 44, 130], fill=(170, 110, 66))
        d.rectangle([x + 19, 128, x + 25, 146], fill=(110, 70, 42))
        d.rectangle([x + 15, 110, x + 27, 119], fill=(250, 248, 242))
        d.arc([x + 25, 111, x + 33, 118], 270, 90, fill=(250, 248, 242), width=2)
        for k in range(3):
            d.arc([x + 17 + k * 4, 96, x + 23 + k * 4, 110], 90, 270, fill=(245, 240, 235), width=2)
    return grain(im, 5, 122)


def bg_pasarela():
    im = vgrad((34, 8, 48), (96, 20, 84), (52, 12, 60), 0.6)
    d = ImageDraw.Draw(im)
    stars(d, 90, 131, 70, (255, 210, 240))
    for i, x in enumerate(range(14, W, 30)):  # focos
        c = [(255, 90, 160), (255, 210, 80), (120, 220, 255)][i % 3]
        im = glow(im, x, 16, 18, tuple(v // 2 for v in c), 0.5); d = ImageDraw.Draw(im)
        d.ellipse([x - 5, 11, x + 5, 21], fill=c)
        d.point((x - 2, 14), fill=(255, 255, 255))
        d.polygon([(x, 21), (x - 26, 118), (x + 26, 118)], fill=tuple(v // 4 for v in c))
    # pasarela en perspectiva
    d.polygon([(96, 84), (144, 84), (196, H), (44, H)], fill=(240, 120, 180))
    d.polygon([(108, 84), (132, 84), (164, H), (76, H)], fill=(252, 170, 210))
    for y in range(92, H, 12):
        t = (y - 84) / 76.0
        d.line([96 - 52 * t, y, 144 + 52 * t, y], fill=(255, 225, 245), width=2)
    for side in (0, 1):
        for k in range(6):
            y = 92 + k * 12
            t = (y - 84) / 76.0
            x = (96 - 52 * t - 14) if side == 0 else (144 + 52 * t + 8)
            d.ellipse([x, y, x + 7, y + 7], fill=(255, 220, 90))
    d.rectangle([0, 112, 52, H], fill=(44, 14, 58)); d.rectangle([188, 112, W, H], fill=(44, 14, 58))
    return grain(im, 5, 132)


BGS = [('titulo', bg_title), ('campo', bg_campo), ('cueva', bg_cueva),
       ('bosque', bg_bosque), ('torre', bg_torre), ('desierto', bg_desierto),
       ('lago', bg_lago), ('volcan', bg_volcan), ('niebla', bg_niebla),
       ('castillo', bg_castillo), ('santuario', bg_santuario),
       ('cafe', bg_cafe), ('pasarela', bg_pasarela)]

# ---------------------------------------------------------------- musica PCM
# Notas MIDI. Cada tema: tempo, progresion de acordes (raiz MIDI, tipo),
# melodia por compas (16 pasos de semicorchea, -1 silencio, grado sobre la raiz
# usando la escala), estilo de bateria y timbre.
SCALE = [0, 2, 4, 5, 7, 9, 11, 12, 14, 16, 17, 19, 21, 23, 24]
MINOR = [0, 2, 3, 5, 7, 8, 10, 12, 14, 15, 17, 19, 20, 22, 24]


def mel(*bars):
    """Cada compas: 8 corcheas como grados (o -1). Devuelve lista de 16*compases."""
    out = []
    for b in bars:
        for n in b:
            out += [n, -2]  # nota + sostenido
    return out


TRACKS = [
    # 0 pueblo/campo: alegre en Do mayor
    dict(bpm=112, root=60, scale=SCALE, drums=1, wave='tri',
         chords=[(0, 'M'), (7, 'M'), (9, 'm'), (5, 'M'), (0, 'M'), (7, 'M'), (5, 'M'), (7, 'M')],
         melody=mel([7, 9, 11, 9, 7, 4, 7, -1], [9, 11, 12, 11, 9, 7, 9, -1],
                    [11, 12, 14, 12, 11, 9, 7, 9], [9, 7, 4, 7, 9, -1, 7, -1],
                    [7, 9, 11, 9, 7, 4, 7, -1], [9, 11, 12, 14, 12, 11, 9, 11],
                    [12, 11, 9, 7, 9, 7, 4, 2], [4, 7, 9, 7, 7, -1, -1, -1])),
    # 1 batalla: menor rapido con bateria fuerte
    dict(bpm=148, root=57, scale=MINOR, drums=2, wave='saw',
         chords=[(0, 'm'), (0, 'm'), (8, 'M'), (10, 'M'), (0, 'm'), (0, 'm'), (5, 'm'), (7, 'M')],
         melody=mel([7, 7, 10, 7, 12, 10, 7, 5], [7, 7, 10, 7, 14, 12, 10, 7],
                    [10, 10, 12, 10, 15, 12, 10, 8], [12, 10, 8, 10, 12, -1, 10, -1],
                    [7, 7, 10, 7, 12, 10, 7, 5], [7, 10, 12, 14, 15, 14, 12, 10],
                    [12, 12, 10, 8, 10, 8, 5, 3], [7, 5, 3, 2, 7, -1, -1, -1])),
    # 2 titulo: arpegio soñador
    dict(bpm=84, root=62, scale=SCALE, drums=0, wave='sine',
         chords=[(0, 'M'), (9, 'm'), (5, 'M'), (7, 'M'), (0, 'M'), (9, 'm'), (5, 'M'), (7, 'M')],
         melody=mel([11, -1, 9, -1, 7, -1, 9, -1], [12, -1, 11, -1, 9, -1, 7, -1],
                    [9, -1, 11, -1, 12, -1, 14, -1], [12, -1, 11, -1, 9, -1, -1, -1],
                    [11, -1, 9, -1, 7, -1, 9, -1], [14, -1, 12, -1, 11, -1, 12, -1],
                    [11, -1, 9, -1, 7, -1, 4, -1], [7, -1, -1, -1, -1, -1, -1, -1])),
    # 3 cueva/torre/castillo: oscuro y lento
    dict(bpm=76, root=55, scale=MINOR, drums=1, wave='sine',
         chords=[(0, 'm'), (8, 'M'), (3, 'M'), (10, 'M'), (0, 'm'), (8, 'M'), (5, 'm'), (7, 'M')],
         melody=mel([7, -1, -1, 10, -1, 7, -1, -1], [8, -1, -1, 12, -1, 10, -1, -1],
                    [10, -1, -1, 8, -1, 7, -1, -1], [5, -1, 7, -1, 3, -1, -1, -1],
                    [7, -1, -1, 10, -1, 12, -1, -1], [14, -1, -1, 12, -1, 10, -1, -1],
                    [12, -1, 10, -1, 8, -1, 7, -1], [7, -1, -1, -1, -1, -1, -1, -1])),
    # 4 desierto/volcan: escala con color oriental (menor armonica aprox)
    dict(bpm=120, root=59, scale=[0, 2, 3, 6, 7, 8, 11, 12, 14, 15, 18, 19, 20, 23, 24], drums=2, wave='tri',
         chords=[(0, 'm'), (0, 'm'), (8, 'M'), (7, 'M'), (0, 'm'), (5, 'm'), (8, 'M'), (7, 'M')],
         melody=mel([7, 10, 11, 10, 7, 6, 7, -1], [7, 10, 12, 11, 10, 7, 10, -1],
                    [12, 11, 10, 11, 12, 14, 12, 11], [11, 10, 7, 10, 11, -1, 10, -1],
                    [7, 10, 11, 10, 7, 6, 7, -1], [14, 12, 11, 12, 14, 15, 14, 12],
                    [11, 10, 8, 10, 11, 10, 7, 6], [7, -1, 10, -1, 7, -1, -1, -1])),
    # 5 cafe/lago: jazz suave mayor septima
    dict(bpm=92, root=65, scale=SCALE, drums=1, wave='sine',
         chords=[(0, 'M7'), (9, 'm7'), (2, 'm7'), (7, '7'), (0, 'M7'), (9, 'm7'), (5, 'M7'), (7, '7')],
         melody=mel([9, 11, 12, 11, 9, 7, 9, -1], [11, 12, 11, 9, 7, 9, 11, -1],
                    [12, 14, 12, 11, 12, 11, 9, 7], [9, 7, 4, 7, 9, -1, -1, -1],
                    [9, 11, 12, 14, 12, 11, 9, 11], [12, 11, 9, 11, 12, 14, 16, 14],
                    [12, 11, 9, 7, 9, 7, 4, 2], [4, 7, 9, 11, 12, -1, -1, -1])),
    # 6 pasarela: pop bailable
    dict(bpm=128, root=62, scale=SCALE, drums=2, wave='square',
         chords=[(0, 'M'), (7, 'M'), (9, 'm'), (5, 'M'), (0, 'M'), (7, 'M'), (5, 'M'), (7, 'M')],
         melody=mel([7, 7, 9, 11, 12, 11, 9, 7], [9, 9, 11, 12, 14, 12, 11, 9],
                    [11, 11, 12, 14, 16, 14, 12, 11], [12, 11, 9, 7, 9, -1, 11, -1],
                    [7, 7, 9, 11, 12, 11, 9, 7], [14, 14, 12, 11, 12, 14, 16, 14],
                    [16, 14, 12, 11, 12, 11, 9, 7], [9, 11, 12, 11, 12, -1, -1, -1])),
    # 7 final/santuario: himno epico
    dict(bpm=100, root=60, scale=SCALE, drums=2, wave='saw',
         chords=[(0, 'M'), (5, 'M'), (9, 'm'), (7, 'M'), (0, 'M'), (5, 'M'), (7, 'M'), (0, 'M')],
         melody=mel([7, -1, 11, -1, 12, -1, 11, 9], [11, -1, 12, -1, 14, -1, 12, 11],
                    [12, -1, 14, -1, 16, -1, 14, 12], [14, -1, 12, -1, 11, -1, -1, -1],
                    [7, -1, 11, -1, 12, -1, 14, 16], [19, -1, 16, -1, 14, -1, 12, 14],
                    [16, -1, 14, -1, 12, -1, 11, 9], [12, -1, -1, -1, -1, -1, -1, -1])),
]

CHORD_TONES = {'M': [0, 4, 7], 'm': [0, 3, 7], 'M7': [0, 4, 7, 11], 'm7': [0, 3, 7, 10], '7': [0, 4, 7, 10]}


def freq(midi):
    return 440.0 * 2 ** ((midi - 69) / 12.0)


def tone(n, f, kind, vol, attack=0.008, decay=0.0):
    t = np.arange(n) / SR
    ph = 2 * np.pi * f * t
    if kind == 'sine':
        w = np.sin(ph) + 0.35 * np.sin(2 * ph) + 0.12 * np.sin(3 * ph)
    elif kind == 'tri':
        w = 2 * np.abs(2 * ((f * t) % 1.0) - 1) - 1
        w = -w + 0.25 * np.sin(ph)
    elif kind == 'saw':
        w = 2 * ((f * t) % 1.0) - 1
        w = 0.7 * w + 0.5 * np.sin(ph)
    else:  # square suave
        w = np.tanh(2.2 * np.sin(ph))
    env = np.minimum(1.0, t / attack)
    if decay:
        env *= np.exp(-t * decay)
    else:
        rel = np.minimum(1.0, (n / SR - t) / 0.03)
        env *= np.clip(rel, 0, 1)
    return (w * env * vol).astype(np.float64)


def drum(kind, vol):
    if kind == 'kick':
        n = int(0.14 * SR); t = np.arange(n) / SR
        f = 130 * np.exp(-t * 22) + 42
        return np.sin(2 * np.pi * np.cumsum(f) / SR) * np.exp(-t * 16) * vol
    if kind == 'snare':
        n = int(0.11 * SR); t = np.arange(n) / SR
        rng = np.random.default_rng(7)
        return (rng.standard_normal(n) * 0.8 + np.sin(2 * np.pi * 190 * t) * 0.5) * np.exp(-t * 30) * vol
    n = int(0.045 * SR); t = np.arange(n) / SR  # hat
    rng = np.random.default_rng(9)
    x = rng.standard_normal(n)
    x = np.diff(np.concatenate([[0], x]))
    return x * np.exp(-t * 90) * vol


def render_track(tr):
    spb = 60.0 / tr['bpm']          # segundos por negra
    step = spb / 4                   # semicorchea
    bars = len(tr['chords'])
    total = int(bars * 16 * step * SR)
    buf = np.zeros(total + SR // 2)
    scale = tr['scale']

    def add(sig, at):
        i = int(at * SR)
        j = min(len(buf), i + len(sig))
        if j > i:
            buf[i:j] += sig[:j - i]

    for bar in range(bars):
        off, kind = tr['chords'][bar]
        root = tr['root'] + off
        t0 = bar * 16 * step
        tones = CHORD_TONES[kind]
        # pad de acordes (2 octavas, suave)
        for tn in tones:
            add(tone(int(16 * step * SR), freq(root + tn), 'sine', 0.055, attack=0.25), t0)
        # bajo: raiz en negras, quinta en el 3
        for beat in range(4):
            midi = root - 24 + (7 if beat == 2 else 0)
            add(tone(int(step * 3.4 * SR), freq(midi), 'tri', 0.30, decay=2.2), t0 + beat * 4 * step)
        # arpegio de semicorcheas
        arp = [tones[i % len(tones)] + 12 * (i // len(tones)) for i in range(8)]
        for s in range(16):
            midi = root + 12 + arp[s % 8]
            add(tone(int(step * 1.8 * SR), freq(midi), 'sine', 0.075, decay=9), t0 + s * step)
        # bateria
        if tr['drums']:
            for beat in range(4):
                add(drum('kick', 0.55 if tr['drums'] == 2 else 0.34), t0 + beat * 4 * step)
                if beat % 2 == 1:
                    add(drum('snare', 0.34 if tr['drums'] == 2 else 0.18), t0 + beat * 4 * step)
            for s in range(0, 16, 2):
                add(drum('hat', 0.13 if s % 4 == 2 else 0.07), t0 + s * step)
    # melodia
    notes = tr['melody']
    i = 0
    while i < len(notes):
        g = notes[i]
        if g < 0:
            i += 1
            continue
        j = i + 1
        while j < len(notes) and notes[j] == -2:
            j += 1
        dur = (j - i) * step
        midi = tr['root'] + 12 + scale[min(g, len(scale) - 1)]
        add(tone(int(dur * SR * 0.96), freq(midi), tr['wave'], 0.30, decay=0.7), i * step)
        add(tone(int(dur * SR * 0.96), freq(midi) * 2, 'sine', 0.07, decay=1.4), i * step)
        i = j
    buf = buf[:total]
    # crossfade de loop (ultimos 40 ms sobre el inicio) y normalizar
    fade = int(0.04 * SR)
    buf[:fade] = buf[:fade] * np.linspace(0.4, 1, fade) + buf[-fade:] * np.linspace(0.6, 0, fade) * 0
    peak = np.max(np.abs(buf)) or 1
    buf = buf / peak * 0.92
    return np.clip(np.round(buf * 127), -128, 127).astype(np.int8)


def main():
    os.makedirs(BGDIR, exist_ok=True)
    blob = bytearray()
    bg_off = []
    for name, fn in BGS:
        im = fn()
        im.save(os.path.join(BGDIR, name + '.png'))
        a = np.asarray(im).astype(np.uint16)
        rgb555 = (a[:, :, 0] >> 3) | ((a[:, :, 1] >> 3) << 5) | ((a[:, :, 2] >> 3) << 10)
        bg_off.append(len(blob))
        blob += rgb555.astype('<u2').tobytes()
        print('fondo', name, W * H * 2, 'bytes')
    tr_off, tr_len, tr_frames = [], [], []
    for i, tr in enumerate(TRACKS):
        if len(blob) % 4:
            blob += b'\x00' * (4 - len(blob) % 4)
        pcm = render_track(tr)
        tr_off.append(len(blob)); tr_len.append(len(pcm))
        tr_frames.append(int(len(pcm) / SR * 59.7275))
        blob += pcm.tobytes()
        print(f'tema {i}: {len(pcm)/SR:.1f}s, {len(pcm)} bytes PCM')
    with open(os.path.join(ROOT, 'src', 'media.bin'), 'wb') as f:
        f.write(blob)
    with open(os.path.join(ROOT, 'src', 'media.h'), 'w') as f:
        f.write('/* Generado por tools/make_media.py. No editar a mano. */\n')
        f.write('extern const unsigned char MEDIA_BIN[];\n')
        f.write(f'#define BG_BYTES {W*H*2}\n')
        f.write('static const int BG_OFF[%d]={%s};\n' % (len(bg_off), ','.join(map(str, bg_off))))
        f.write('static const int TRK_OFF[8]={%s};\n' % ','.join(map(str, tr_off)))
        f.write('static const int TRK_FRAMES[8]={%s};\n' % ','.join(map(str, tr_frames)))
    with open(os.path.join(ROOT, 'src', 'media.s'), 'w') as f:
        f.write('    .section .rodata\n    .global MEDIA_BIN\n    .balign 4\n'
                'MEDIA_BIN:\n    .incbin "src/media.bin"\n')
    print('media.bin total:', len(blob), 'bytes')


if __name__ == '__main__':
    main()
