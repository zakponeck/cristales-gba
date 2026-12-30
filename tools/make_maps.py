#!/usr/bin/env python3
"""Genera src/maps.h: el pueblo (estilo Pokemon GBA) y los interiores de las casas.
Uso: python3 tools/make_maps.py"""
import os
ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))

def blank(w, h, ch='.'):
    return [[ch] * w for _ in range(h)]

def put(m, x, y, ch):
    if 0 <= y < len(m) and 0 <= x < len(m[0]):
        m[y][x] = ch

def rect(m, x, y, w, h, ch):
    for j in range(h):
        for i in range(w):
            put(m, x + i, y + j, ch)

def house(m, x, y, ridge, roof, door):
    """Casa de 5x4: caballete, tejado, pared con ventanas, pared con puerta."""
    for i in range(5):
        put(m, x + i, y, ridge); put(m, x + i, y + 1, roof)
    for i, c in enumerate('HhhhH'):
        put(m, x + i, y + 2, c)
    for i, c in enumerate('HhXhH'.replace('X', door)):
        put(m, x + i, y + 3, c)
    return (x + 2, y + 3)

def town():
    W, H = 40, 28
    m = blank(W, H)
    # arboles de borde (2 filas arriba, 1 en el resto)
    rect(m, 0, 0, W, 2, 'T'); rect(m, 0, H - 1, W, 1, 'T')
    rect(m, 0, 0, 1, H, 'T'); rect(m, W - 1, 0, 1, H, 'T')
    # calles
    rect(m, 19, 2, 2, H - 2, ',')          # calle vertical
    rect(m, 3, 13, 34, 2, ',')             # calle horizontal
    m[H - 1][19] = m[H - 1][20] = 'E'      # salida sur
    # casas: posada (roja), tienda (azul), dos casas verdes
    doors = {}
    doors['inn'] = house(m, 5, 8, 'Q', 'R', 'D')
    doors['homeA'] = house(m, 12, 8, 'U', 'u', 'O')
    doors['shop'] = house(m, 26, 8, 'q', 'r', 'S')
    doors['homeB'] = house(m, 33, 8, 'U', 'u', 'P')
    for k, (dx, dy) in doors.items():
        put(m, dx, dy + 1, ',')            # camino de la puerta a la calle
        put(m, dx + 2, dy + 1, 'i')        # cartel junto a la puerta
        put(m, dx - 1, dy + 1, 'F'); put(m, dx + 1, dy + 1, '.')
    # cartel de bienvenida a la entrada sur
    put(m, 18, 25, 'i')
    put(m, 39, 14, 'M')  # puerta este al Jardin Aurora (v1.8.0)
    # estanque abajo a la izquierda
    for (x, y, w, h) in [(5, 19, 6, 4), (6, 18, 4, 1), (6, 23, 4, 1)]:
        rect(m, x, y, w, h, 'W')
    # jardin de flores abajo a la derecha
    rect(m, 26, 18, 8, 5, 'F')
    for x in range(25, 35):
        put(m, x, 17, 'f'); put(m, x, 23, 'f')
    for y in range(17, 24):
        put(m, 25, y, 'f'); put(m, 34, y, 'f')
    put(m, 25, 20, ','); put(m, 25, 21, ',')  # entrada del jardin
    put(m, 25, 20, '.'); put(m, 25, 21, '.')
    # arboles sueltos
    for (x, y) in [(3, 3), (4, 5), (8, 3), (12, 4), (15, 3), (23, 3), (27, 4), (31, 3), (36, 4), (35, 6), (3, 7),
                   (2, 16), (14, 17), (15, 21), (13, 24), (23, 16), (36, 17), (37, 21), (30, 25), (36, 25), (4, 25)]:
        put(m, x, y, 'T')
    for (x, y) in [(7, 4), (10, 6), (16, 6), (24, 5), (28, 6), (37, 11), (13, 15), (22, 16), (16, 24), (22, 24), (3, 11)]:
        put(m, x, y, 'F')
    # hierba alta decorativa (no provoca batallas en el pueblo)
    return m, doors

def room(w, h, rows):
    m = blank(w, h, 'o')
    rect(m, 0, 0, w, 1, 'w'); rect(m, 0, h - 1, w, 1, 'w')
    rect(m, 0, 0, 1, h, 'w'); rect(m, w - 1, 0, 1, h, 'w')
    for (ch, x, y, ww, hh) in rows:
        rect(m, x, y, ww, hh, ch)
    mat = w // 2 - 1
    put(m, mat, h - 1, 'e'); put(m, mat + 1, h - 1, 'e')
    return m

def inn():
    return room(12, 9, [('s', 1, 1, 3, 1), ('b', 8, 1, 1, 1), ('b', 10, 1, 1, 1), ('p', 4, 5, 4, 2),
                        ('c', 3, 3, 5, 1), ('v', 10, 3, 1, 1), ('v', 1, 6, 1, 1), ('t', 9, 6, 2, 1)])

def shop():
    return room(12, 9, [('s', 1, 1, 4, 1), ('s', 7, 1, 4, 1), ('c', 3, 3, 6, 1), ('p', 4, 5, 4, 2),
                        ('v', 10, 3, 1, 1), ('s', 1, 4, 1, 2)])

def homea():
    return room(10, 8, [('b', 1, 1, 1, 1), ('s', 3, 1, 3, 1), ('t', 6, 3, 2, 1), ('p', 3, 4, 4, 2), ('v', 8, 1, 1, 1)])

def homeb():
    return room(10, 8, [('s', 1, 1, 2, 1), ('s', 7, 1, 2, 1), ('t', 4, 3, 2, 2), ('p', 3, 5, 4, 1), ('b', 8, 4, 1, 1)])

def emit(name, m):
    rows = [''.join(r) for r in m]
    assert len({len(r) for r in rows}) == 1, name
    return (f'static const char*const {name}[{len(rows)}]={{\n' +
            ',\n'.join(f'"{r}"' for r in rows) + '};\n')

if __name__ == '__main__':
    t, doors = town()
    out = ['/* Generado por tools/make_maps.py. No editar a mano. */\n']
    out.append(emit('TOWN', t)); out.append(emit('INN', inn())); out.append(emit('SHOP', shop()))
    out.append(emit('HOMEA', homea())); out.append(emit('HOMEB', homeb()))
    out.append('/* puertas del pueblo (x,y): posada, casa A, tienda, casa B */\n')
    out.append('static const unsigned char TOWN_DOORS[4][2]={' +
               ','.join('{%d,%d}' % doors[k] for k in ('inn', 'homeA', 'shop', 'homeB')) + '};\n')
    open(os.path.join(ROOT, 'src', 'maps.h'), 'w').write(''.join(out))
    print('maps.h ok'); print('\n'.join(''.join(r) for r in t))
