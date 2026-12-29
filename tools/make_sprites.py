#!/usr/bin/env python3
"""Genera los sprites de Cristales del Cielo como PNG editables y los
convierte a src/sprites.h (datos indexados en la ROM).

  python3 tools/make_sprites.py           # redibuja assets PNG y convierte
  python3 tools/make_sprites.py --assets  # convierte los PNG ya editados

Hojas (assets/):
  heroines.png  8 columnas (direccion*2+frame) x 4 filas (heroina), 16x24
  girls.png     4 heroinas de frente, 24x36
  portraits.png 4 retratos, 40x40
  enemies.png   14 enemigos (tipos 0..13), 40x44
  tiles.png     3 biomas x 21 tiles, 16x16
Puedes editar cualquier PNG en un editor de pixel art y regenerar el header
con --assets sin perder tus cambios.
"""
import os, sys
sys.path.insert(0, os.path.dirname(__file__))
from PIL import Image, ImageDraw
from png2gba import convert

ROOT = os.path.join(os.path.dirname(__file__), '..')
ASSETS = os.path.join(ROOT, 'assets')
T = (0, 0, 0, 0)
SKIN = (255, 205, 160, 255); SKIN_D = (232, 170, 128, 255)
INK = (24, 20, 36, 255); WHITE = (255, 255, 255, 255)
HAIR = [(248, 120, 150), (70, 70, 190), (250, 215, 110), (60, 170, 105)]
HAIR_D = [(205, 75, 110), (45, 45, 140), (215, 175, 70), (35, 125, 75)]
DRESS = [(215, 55, 95), (80, 65, 205), (235, 235, 245), (45, 145, 80)]
DRESS_D = [(165, 35, 70), (55, 45, 155), (195, 200, 220), (30, 105, 55)]
ACC = [(250, 195, 60), (80, 205, 250), (250, 115, 160), (250, 165, 50)]


def C(rgb):
    return rgb + (255,)


def heroine(who, direction, frame):
    """16x24, direction 0 arriba 1 abajo 2 izquierda 3 derecha."""
    im = Image.new('RGBA', (16, 24), T); d = ImageDraw.Draw(im)
    hair, hd, dr, dd, ac = C(HAIR[who]), C(HAIR_D[who]), C(DRESS[who]), C(DRESS_D[who]), C(ACC[who])
    leg = frame
    d.ellipse([1, 21, 14, 23], fill=(10, 40, 25, 160))
    # piernas y zapatos alternando
    d.rectangle([5 + leg * 2, 17, 7 + leg * 2, 21], fill=SKIN)
    d.rectangle([9 - leg * 2, 17, 11 - leg * 2, 21], fill=SKIN_D)
    d.rectangle([4 + leg * 2, 21, 7 + leg * 2, 22], fill=INK)
    d.rectangle([9 - leg * 2, 21, 12 - leg * 2, 22], fill=INK)
    # vestido con sombreado y cinturon
    d.polygon([(5, 10), (11, 10), (14, 18), (2, 18)], fill=dr)
    d.polygon([(8, 10), (11, 10), (14, 18), (8, 18)], fill=dd)
    d.rectangle([5, 10, 11, 11], fill=ac)
    d.point([(4, 16), (6, 17), (12, 16)], fill=WHITE)
    # brazos balanceandose
    d.rectangle([2, 11 + leg, 3, 15 + leg], fill=SKIN)
    d.rectangle([12, 12 - leg, 13, 16 - leg], fill=SKIN)
    # pelo trasero y cabeza
    d.rectangle([3, 1, 12, 11], fill=hair)
    d.rectangle([10, 1, 12, 11], fill=hd)
    if direction == 0:
        d.ellipse([3, 0, 12, 9], fill=hair)
        d.line([5, 1, 5, 10], fill=WHITE)
    else:
        d.ellipse([4, 1, 11, 9], fill=SKIN)
        d.rectangle([3, 0, 12, 3], fill=hair)
        d.rectangle([3, 3, 4, 9], fill=hair); d.rectangle([11, 3, 12, 9], fill=hd)
        d.line([5, 1, 7, 3], fill=WHITE)
        if direction == 1:
            d.rectangle([5, 6, 6, 7], fill=INK); d.rectangle([9, 6, 10, 7], fill=INK)
            d.point([(5, 6), (9, 6)], fill=WHITE)
            d.point([(4, 8), (11, 8)], fill=(250, 150, 150, 255))
            d.point([(7, 9), (8, 9)], fill=(190, 70, 90, 255))
        elif direction == 2:
            d.rectangle([5, 6, 6, 7], fill=INK); d.point((5, 6), fill=WHITE)
        else:
            d.rectangle([9, 6, 10, 7], fill=INK); d.point((9, 6), fill=WHITE)
    d.ellipse([11, 0, 14, 3], fill=ac)  # lazo/gema
    d.point((12, 1), fill=WHITE)
    return im


def girl(who):
    """24x36 de frente para batalla/titulo."""
    im = Image.new('RGBA', (24, 36), T); d = ImageDraw.Draw(im)
    hair, hd, dr, dd, ac = C(HAIR[who]), C(HAIR_D[who]), C(DRESS[who]), C(DRESS_D[who]), C(ACC[who])
    d.ellipse([2, 32, 21, 35], fill=(10, 40, 25, 160))
    d.rectangle([8, 27, 10, 33], fill=SKIN); d.rectangle([13, 27, 15, 33], fill=SKIN_D)
    d.rectangle([7, 33, 10, 34], fill=INK); d.rectangle([13, 33, 16, 34], fill=INK)
    d.rectangle([4, 2, 19, 20], fill=hair); d.rectangle([16, 2, 19, 20], fill=hd)
    d.polygon([(8, 15), (16, 15), (21, 29), (3, 29)], fill=dr)
    d.polygon([(12, 15), (16, 15), (21, 29), (12, 29)], fill=dd)
    d.rectangle([8, 15, 16, 17], fill=ac)
    d.point([(6, 24), (9, 26), (17, 24), (14, 27)], fill=WHITE)
    # armas
    if who == 0:
        d.line([19, 20, 23, 6], fill=(225, 232, 240, 255), width=2); d.line([18, 21, 20, 18], fill=ac, width=2)
    elif who == 1:
        d.line([20, 27, 22, 7], fill=(120, 80, 45, 255), width=2); d.ellipse([19, 2, 23, 7], fill=ac); d.point((21, 4), fill=WHITE)
    elif who == 2:
        d.line([20, 27, 21, 8], fill=(190, 160, 80, 255), width=2); d.ellipse([18, 3, 23, 8], fill=ac)
    else:
        d.arc([15, 8, 24, 27], 270, 90, fill=(140, 90, 45, 255), width=2); d.line([19, 9, 19, 26], fill=WHITE)
    d.rectangle([5, 16, 7, 23], fill=SKIN); d.rectangle([17, 16, 19, 23], fill=SKIN)
    d.ellipse([6, 2, 17, 13], fill=SKIN)
    d.rectangle([5, 1, 18, 5], fill=hair); d.rectangle([5, 5, 7, 14], fill=hair); d.rectangle([16, 5, 18, 14], fill=hd)
    d.polygon([(8, 5), (11, 5), (9, 9)], fill=hair); d.polygon([(13, 5), (16, 5), (14, 9)], fill=hair)
    d.line([7, 2, 10, 5], fill=WHITE)
    d.rectangle([8, 9, 9, 11], fill=INK); d.rectangle([14, 9, 15, 11], fill=INK)
    d.point([(8, 9), (14, 9)], fill=WHITE)
    d.ellipse([6, 11, 8, 13], fill=(250, 150, 150, 255)); d.ellipse([15, 11, 17, 13], fill=(250, 150, 150, 255))
    d.rectangle([11, 12, 12, 12], fill=(190, 70, 90, 255))
    d.ellipse([17, 1, 21, 5], fill=ac); d.point((19, 2), fill=WHITE)
    d.ellipse([10, 16, 13, 19], fill=ac)
    return im


def portrait(who):
    im = Image.new('RGBA', (40, 40), T); d = ImageDraw.Draw(im)
    hair, hd, dr, dd, ac = C(HAIR[who]), C(HAIR_D[who]), C(DRESS[who]), C(DRESS_D[who]), C(ACC[who])
    d.rectangle([7, 3, 32, 37], fill=hair); d.rectangle([27, 3, 32, 37], fill=hd)
    d.polygon([(10, 30), (30, 30), (36, 40), (4, 40)], fill=dr)
    d.polygon([(20, 30), (30, 30), (36, 40), (20, 40)], fill=dd)
    d.ellipse([10, 5, 29, 27], fill=SKIN)
    d.rectangle([8, 3, 31, 10], fill=hair)
    d.polygon([(12, 10), (18, 10), (14, 17)], fill=hair)
    d.polygon([(22, 10), (28, 10), (25, 17)], fill=hair)
    d.line([11, 4, 17, 9], fill=WHITE, width=2)
    d.rectangle([14, 16, 16, 20], fill=INK); d.rectangle([24, 16, 26, 20], fill=INK)
    d.point([(14, 16), (24, 16), (15, 18), (25, 18)], fill=WHITE)
    d.line([13, 15, 12, 14], fill=INK); d.line([27, 15, 28, 14], fill=INK)
    d.ellipse([11, 21, 15, 24], fill=(250, 150, 150, 255))
    d.ellipse([25, 21, 29, 24], fill=(250, 150, 150, 255))
    d.rectangle([18, 24, 21, 25], fill=(190, 70, 90, 255))
    d.ellipse([29, 4, 35, 10], fill=ac); d.point((32, 6), fill=WHITE)
    d.ellipse([17, 31, 22, 36], fill=ac); d.point((19, 33), fill=WHITE)
    return im


def enemy(t):
    im = Image.new('RGBA', (40, 44), T); d = ImageDraw.Draw(im)
    d.ellipse([4, 39, 35, 43], fill=(10, 40, 25, 160))
    def eyes(x1, x2, y, c=(20, 16, 32, 255)):
        d.ellipse([x1, y, x1+3, y+4], fill=c); d.ellipse([x2, y, x2+3, y+4], fill=c)
        d.point([(x1+1, y+1), (x2+1, y+1)], fill=WHITE)
    if t == 0:  # slime cristal
        d.ellipse([5, 16, 35, 41], fill=(70, 200, 220, 255)); d.ellipse([10, 20, 22, 28], fill=(160, 240, 250, 255))
        d.polygon([(15, 16), (20, 3), (26, 16)], fill=(120, 230, 245, 255)); eyes(13, 24, 27)
        d.arc([16, 30, 24, 36], 15, 165, fill=INK, width=2)
    elif t == 1:  # murcielago
        d.polygon([(2, 12), (16, 18), (8, 26), (2, 22)], fill=(95, 65, 140, 255))
        d.polygon([(38, 12), (24, 18), (32, 26), (38, 22)], fill=(95, 65, 140, 255))
        d.ellipse([13, 12, 27, 32], fill=(125, 90, 170, 255))
        d.polygon([(14, 13), (16, 5), (19, 12)], fill=(125, 90, 170, 255))
        d.polygon([(21, 12), (25, 5), (26, 13)], fill=(125, 90, 170, 255))
        eyes(16, 22, 18, (250, 60, 60, 255)); d.polygon([(18, 26), (20, 26), (19, 30)], fill=WHITE)
    elif t == 2:  # golem
        d.rectangle([8, 14, 32, 40], fill=(110, 110, 125, 255)); d.rectangle([12, 4, 28, 16], fill=(135, 135, 150, 255))
        d.rectangle([2, 18, 8, 36], fill=(90, 90, 105, 255)); d.rectangle([32, 18, 38, 36], fill=(90, 90, 105, 255))
        d.polygon([(15, 4), (20, 0), (25, 4)], fill=(80, 220, 240, 255)); eyes(15, 22, 9, (250, 170, 50, 255))
        d.line([12, 24, 20, 30], fill=(70, 70, 85, 255), width=2); d.line([28, 22, 22, 32], fill=(70, 70, 85, 255), width=2)
    elif t == 3:  # zorro igneo
        d.ellipse([4, 22, 30, 38], fill=(235, 120, 40, 255)); d.ellipse([24, 14, 38, 29], fill=(245, 145, 55, 255))
        d.polygon([(26, 15), (28, 5), (32, 14)], fill=(235, 120, 40, 255)); d.polygon([(32, 14), (36, 6), (37, 16)], fill=(235, 120, 40, 255))
        d.polygon([(4, 24), (0, 12), (12, 20)], fill=(250, 180, 60, 255)); eyes(29, 34, 20)
        d.point((37, 25), fill=INK)
    elif t == 4:  # hada sombria
        d.ellipse([1, 14, 16, 22], fill=(200, 220, 255, 200)); d.ellipse([24, 14, 39, 22], fill=(200, 220, 255, 200))
        d.polygon([(13, 20), (27, 20), (32, 40), (8, 40)], fill=(90, 65, 140, 255))
        d.ellipse([13, 6, 27, 21], fill=(235, 210, 205, 255)); d.rectangle([12, 4, 28, 10], fill=(70, 50, 110, 255))
        eyes(16, 22, 13, (250, 70, 130, 255))
    elif t == 5:  # guardian
        d.rectangle([6, 16, 34, 42], fill=(70, 75, 110, 255)); d.rectangle([11, 6, 29, 18], fill=(90, 95, 135, 255))
        d.rectangle([0, 20, 6, 40], fill=(55, 60, 90, 255)); d.rectangle([34, 20, 40, 40], fill=(55, 60, 90, 255))
        d.polygon([(13, 7), (20, 0), (27, 7)], fill=(90, 225, 250, 255)); eyes(14, 23, 11, (250, 60, 90, 255))
        d.ellipse([16, 24, 24, 32], fill=(140, 240, 255, 255))
    elif t == 6:  # lobo luna
        d.ellipse([4, 22, 30, 38], fill=(105, 110, 140, 255)); d.ellipse([24, 14, 38, 29], fill=(125, 130, 160, 255))
        d.polygon([(26, 15), (28, 5), (32, 14)], fill=(105, 110, 140, 255)); d.polygon([(32, 14), (36, 6), (37, 16)], fill=(105, 110, 140, 255))
        d.polygon([(4, 24), (0, 14), (12, 20)], fill=(150, 155, 185, 255)); eyes(29, 34, 20, (250, 230, 90, 255))
    elif t == 7:  # bruja bosque
        d.polygon([(11, 18), (29, 18), (34, 42), (6, 42)], fill=(70, 45, 110, 255))
        d.ellipse([13, 8, 27, 22], fill=(235, 205, 180, 255))
        d.polygon([(6, 11), (34, 11), (24, 2), (16, 2)], fill=(45, 35, 80, 255))
        eyes(16, 22, 15, (110, 250, 110, 255))
        d.line([30, 36, 37, 12], fill=(120, 80, 45, 255), width=2); d.ellipse([34, 6, 39, 12], fill=(110, 250, 110, 255))
    elif t == 8:  # caballero sombra
        d.rectangle([10, 16, 30, 42], fill=(80, 85, 115, 255)); d.rectangle([12, 4, 28, 17], fill=(105, 110, 140, 255))
        d.rectangle([14, 10, 26, 13], fill=INK); eyes(15, 22, 10, (250, 60, 90, 255))
        d.polygon([(14, 4), (20, 0), (26, 4)], fill=(200, 60, 80, 255))
        d.line([31, 38, 38, 10], fill=(225, 232, 240, 255), width=3)
        d.rectangle([4, 20, 10, 34], fill=(65, 70, 100, 255))
    elif t == 9:  # reina sombra
        d.ellipse([0, 16, 15, 25], fill=(150, 80, 190, 200)); d.ellipse([25, 16, 40, 25], fill=(150, 80, 190, 200))
        d.polygon([(12, 20), (28, 20), (35, 42), (5, 42)], fill=(80, 40, 120, 255))
        d.ellipse([13, 7, 27, 22], fill=(240, 215, 210, 255)); d.rectangle([12, 5, 28, 11], fill=(60, 30, 95, 255))
        d.polygon([(14, 6), (17, 0), (20, 5), (23, 0), (26, 6)], fill=(250, 200, 70, 255))
        eyes(16, 22, 14, (250, 60, 110, 255))
    elif t == 10:  # coyote sol
        d.ellipse([4, 22, 30, 38], fill=(220, 170, 95, 255)); d.ellipse([24, 14, 38, 29], fill=(235, 190, 115, 255))
        d.polygon([(26, 15), (28, 5), (32, 14)], fill=(220, 170, 95, 255)); d.polygon([(32, 14), (36, 6), (37, 16)], fill=(220, 170, 95, 255))
        d.polygon([(4, 24), (0, 14), (12, 20)], fill=(245, 210, 140, 255)); eyes(29, 34, 20)
    elif t == 11:  # nomada arena
        d.polygon([(11, 18), (29, 18), (34, 42), (6, 42)], fill=(225, 190, 130, 255))
        d.ellipse([13, 8, 27, 22], fill=(235, 205, 180, 255))
        d.rectangle([11, 5, 29, 11], fill=(250, 245, 230, 255)); eyes(16, 22, 14)
        d.line([30, 38, 37, 14], fill=(250, 200, 70, 255), width=3)
    elif t == 12:  # escorpion rey
        d.ellipse([5, 24, 32, 40], fill=(185, 130, 60, 255))
        for i in range(4):
            d.line([9 + i * 6, 38, 6 + i * 6, 43], fill=(140, 95, 40, 255), width=2)
        d.line([29, 26, 37, 12], fill=(200, 145, 70, 255), width=4)
        d.ellipse([33, 5, 39, 13], fill=(250, 80, 70, 255))
        d.ellipse([2, 24, 11, 32], fill=(200, 145, 70, 255)); eyes(15, 22, 29, (250, 230, 90, 255))
    else:  # rey de arena
        d.rectangle([7, 16, 33, 42], fill=(225, 180, 95, 255)); d.rectangle([12, 6, 28, 18], fill=(240, 200, 120, 255))
        d.rectangle([0, 20, 7, 40], fill=(200, 155, 75, 255)); d.rectangle([33, 20, 40, 40], fill=(200, 155, 75, 255))
        d.polygon([(12, 7), (15, 0), (20, 6), (25, 0), (28, 7)], fill=(250, 205, 70, 255))
        eyes(14, 23, 11, (250, 70, 70, 255)); d.ellipse([16, 25, 24, 33], fill=(250, 90, 70, 255))
    return im


TILE_CHARS = ".,FTRHDSWCXgE#KBNMYJZ dV"
GROUNDS = [((70, 165, 75), (82, 180, 85)),   # pueblo/campo/bosque
           ((58, 58, 82), (68, 66, 95)),     # cueva/torre
           ((238, 205, 135), (248, 218, 155))]  # desierto


def tile(ch, biome):
    im = Image.new('RGBA', (16, 16), T); d = ImageDraw.Draw(im)
    g1, g2 = GROUNDS[biome]
    for y in range(16):
        for x in range(16):
            d.point((x, y), fill=C(g1 if (x // 4 + y // 4) % 2 else g2))
    d.point([(2, 3), (11, 12), (7, 7)], fill=C(g2))
    if ch == ',' or ch == 'E':
        d.rectangle([0, 0, 15, 15], fill=(205, 175, 130, 255))
        d.point([(3, 5), (11, 11), (7, 2), (13, 6)], fill=(170, 140, 100, 255))
    elif ch == 'F':
        for (x, y, c) in [(4, 6, (250, 110, 170)), (11, 10, (250, 205, 70)), (8, 3, (190, 150, 250))]:
            d.ellipse([x-2, y-2, x+2, y+2], fill=C(c)); d.point((x, y), fill=WHITE)
            d.line([x, y+2, x, y+5], fill=(45, 140, 60, 255))
    elif ch == 'T':
        d.rectangle([7, 10, 9, 15], fill=(120, 75, 40, 255))
        d.ellipse([1, 0, 14, 12], fill=(45, 140, 65, 255))
        d.ellipse([3, 1, 10, 8], fill=(65, 170, 85, 255))
        d.point([(5, 5), (11, 7), (8, 3)], fill=(250, 110, 130, 255))
    elif ch == 'R':
        d.rectangle([0, 0, 15, 15], fill=(195, 70, 80, 255))
        for y in range(0, 16, 4):
            d.line([0, y, 15, y], fill=(150, 45, 60, 255))
        d.point([(4, 2), (11, 6), (6, 10)], fill=(225, 110, 120, 255))
    elif ch == 'H':
        d.rectangle([0, 0, 15, 15], fill=(238, 225, 200, 255))
        d.rectangle([0, 13, 15, 15], fill=(190, 170, 145, 255))
        d.rectangle([2, 4, 6, 9], fill=(110, 190, 230, 255)); d.rectangle([2, 4, 6, 9], outline=(120, 85, 50, 255))
        d.rectangle([10, 4, 13, 9], fill=(250, 220, 130, 255)); d.rectangle([10, 4, 13, 9], outline=(120, 85, 50, 255))
    elif ch in 'DS':
        d.rectangle([0, 0, 15, 15], fill=(238, 225, 200, 255))
        d.rectangle([4, 2, 11, 15], fill=(125, 80, 45, 255))
        d.rectangle([4, 2, 11, 15], outline=(250, 200, 70, 255))
        d.point((10, 9), fill=(250, 200, 70, 255))
    elif ch == 'W':
        d.rectangle([0, 0, 15, 15], fill=(55, 130, 220, 255))
        d.line([1, 5, 6, 5], fill=(160, 220, 255, 255)); d.line([9, 11, 14, 11], fill=(160, 220, 255, 255))
        d.point([(4, 8), (12, 3)], fill=WHITE)
    elif ch == 'C':
        d.polygon([(8, 1), (13, 15), (3, 15)], fill=(90, 215, 240, 255))
        d.polygon([(8, 1), (11, 15), (8, 15)], fill=(170, 245, 255, 255))
        d.point((8, 4), fill=WHITE)
    elif ch == 'X':
        d.rectangle([0, 0, 15, 15], fill=(80, 80, 100, 255))
        d.ellipse([3, 5, 12, 15], fill=(15, 15, 30, 255))
        d.polygon([(2, 0), (14, 0), (11, 5), (5, 5)], fill=(120, 120, 145, 255))
    elif ch == 'g':
        d.rectangle([0, 0, 15, 15], fill=(55, 150, 70, 255))
        for x in range(2, 16, 3):
            d.line([x, 15, x-2, 4], fill=(85, 195, 95, 255))
            d.line([x, 15, x+2, 6], fill=(110, 220, 120, 255))
    elif ch == '#':
        d.rectangle([0, 0, 15, 15], fill=(95, 92, 120, 255))
        d.polygon([(0, 15), (5, 4), (11, 8), (15, 15)], fill=(125, 120, 155, 255))
        d.point([(4, 6), (11, 10)], fill=(170, 165, 195, 255))
    elif ch in 'KJ':
        body = (150, 95, 45, 255) if ch == 'K' else (80, 150, 180, 255)
        d.rectangle([2, 6, 13, 14], fill=body); d.rectangle([2, 4, 13, 7], fill=tuple(min(255, v+35) for v in body[:3]) + (255,))
        d.rectangle([2, 4, 13, 14], outline=(250, 200, 70, 255))
        d.rectangle([7, 8, 8, 11], fill=(250, 200, 70, 255))
    elif ch in 'BNMZV':
        cols = {'B': (90, 225, 250), 'N': (90, 215, 240), 'M': (90, 215, 240),
                'Z': (200, 80, 220), 'V': (250, 190, 70)}[ch]
        d.polygon([(8, 0), (14, 15), (2, 15)], fill=C(cols))
        d.polygon([(8, 0), (11, 15), (8, 15)], fill=WHITE)
        d.point((8, 4), fill=(250, 80, 110, 255))
    elif ch == 'Y':
        d.rectangle([3, 3, 12, 15], fill=(105, 85, 150, 255))
        d.polygon([(1, 4), (8, 0), (15, 4)], fill=(200, 70, 100, 255))
        d.rectangle([6, 8, 9, 15], fill=(25, 20, 45, 255))
    elif ch == 'd':
        d.line([2, 12, 8, 7], fill=(205, 170, 100, 255), width=2)
        d.line([8, 7, 14, 12], fill=(250, 225, 160, 255), width=2)
        d.point((8, 5), fill=(70, 170, 80, 255))
    return im


def sheet(cells, cols, w, h):
    rows = (len(cells) + cols - 1) // cols
    im = Image.new('RGBA', (cols * w, rows * h), T)
    for i, c in enumerate(cells):
        im.paste(c, ((i % cols) * w, (i // cols) * h))
    return im


def draw_assets():
    os.makedirs(ASSETS, exist_ok=True)
    sheet([heroine(w, dr, f) for w in range(4) for dr in range(4) for f in range(2)],
          8, 16, 24).save(os.path.join(ASSETS, 'heroines.png'))
    sheet([girl(w) for w in range(4)], 4, 24, 36).save(os.path.join(ASSETS, 'girls.png'))
    sheet([portrait(w) for w in range(4)], 4, 40, 40).save(os.path.join(ASSETS, 'portraits.png'))
    sheet([enemy(t) for t in range(14)], 7, 40, 44).save(os.path.join(ASSETS, 'enemies.png'))
    sheet([tile(c, b) for b in range(3) for c in TILE_CHARS],
          len(TILE_CHARS), 16, 16).save(os.path.join(ASSETS, 'tiles.png'))


def slice_sheet(name, cols, w, h, count):
    im = Image.open(os.path.join(ASSETS, name)).convert('RGBA')
    return [im.crop(((i % cols) * w, (i // cols) * h,
                     (i % cols) * w + w, (i // cols) * h + h))
            for i in range(count)]


def build_header():
    out = ['/* Generado por tools/make_sprites.py desde assets PNG. No editar a mano. */',
           'typedef struct{unsigned char w,h;const unsigned char*px;const unsigned short*pal;}Sprite;']
    groups = [
        ('HERO', slice_sheet('heroines.png', 8, 16, 24, 32)),
        ('GIRL', slice_sheet('girls.png', 4, 24, 36, 4)),
        ('PORT', slice_sheet('portraits.png', 4, 40, 40, 4)),
        ('ENEM', slice_sheet('enemies.png', 7, 40, 44, 14)),
        ('TILE', slice_sheet('tiles.png', len(TILE_CHARS), 16, 16, 3 * len(TILE_CHARS))),
    ]
    for prefix, cells in groups:
        for i, cell in enumerate(cells):
            out.append(convert(cell, f'{prefix}{i}')[0])
        out.append(f'static const Sprite*const {prefix}_SPR[{len(cells)}]={{' +
                   ','.join(f'&{prefix}{i}' for i in range(len(cells))) + '};')
    # Datos OBJ de hardware: heroinas 16x32 4bpp (8 tiles) + paleta por heroina.
    obj, pals = [], []
    for w in range(4):
        pals.append(convert(slice_sheet('heroines.png', 8, 16, 24, 32)[w * 8], 'TMP')[2])
    for idx in range(32):
        cell = slice_sheet('heroines.png', 8, 16, 24, 32)[idx]
        _, px, pal = convert(cell, 'TMP')
        # remapear a la paleta de la heroina por color RGB555 mas cercano
        who = idx // 8
        remap = [0]
        for c in pal[1:]:
            best, bd = 1, 1 << 30
            for j, pc in enumerate(pals[who][1:], 1):
                dd = sum((a - b) ** 2 for a, b in zip(
                    (c & 31, (c >> 5) & 31, (c >> 10) & 31),
                    (pc & 31, (pc >> 5) & 31, (pc >> 10) & 31)))
                if dd < bd:
                    best, bd = j, dd
            remap.append(best)
        full = [0] * (16 * 32)
        for y in range(24):
            for x in range(16):
                full[(y + 4) * 16 + x] = remap[px[y * 16 + x]]
        # orden de tiles OBJ 1D: tiles de 8x8, izquierda a derecha, arriba a abajo
        for ty in range(4):
            for tx in range(2):
                for y in range(8):
                    for x in range(0, 8, 2):
                        a = full[(ty * 8 + y) * 16 + tx * 8 + x]
                        b = full[(ty * 8 + y) * 16 + tx * 8 + x + 1]
                        obj.append(a | (b << 4))
    out.append(f'static const unsigned char HERO_OBJ[{len(obj)}]={{' +
               ','.join(str(v) for v in obj) + '};')
    out.append('static const unsigned short HERO_OBJ_PAL[4][16]={{' +
               '},{'.join(','.join(str(v) for v in p) for p in pals) + '}};')
    with open(os.path.join(ROOT, 'src', 'sprites.h'), 'w') as f:
        f.write('\n'.join(out) + '\n')
    print('src/sprites.h generado:', sum(len(o) for o in out), 'caracteres')


if __name__ == '__main__':
    if '--assets' not in sys.argv:
        draw_assets()
    build_header()
