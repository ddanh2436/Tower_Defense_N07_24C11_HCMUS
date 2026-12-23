"""Icon 24x24 xep hang ngang -> Tower/assets/new/icons.png. Thu tu phai khop enum Icon trong ui.h"""

import math
import sys

from pix import *

BR = ['7a4a22', 'b9782f', 'e8b04a', 'fff0b8']
ICE = ['3a5fa8', '5aa0dc', 'a4e2f4', 'f1fbff']
NV = ['303843', '6c81a1', 'bbc3d0', 'f1f6f0']
COP = ['7a3b2e', 'b55945', 'e08a52', 'fdd6a0']
I = {}


def ic(fn):
    I[fn.__name__] = fn
    return fn


def star_pts(cx, cy, R1, R2, n=5):
    return [
        (
            cx + math.sin(i * math.pi / n) * (R1 if i % 2 == 0 else R2),
            cy - math.cos(i * math.pi / n) * (R1 if i % 2 == 0 else R2),
        )
        for i in range(2 * n)
    ]


@ic
def bell(c):
    c.cap(12, 3, 12, 5, 1.6, 1.6, 'steel')
    c.poly([(9, 5), (15, 5), (18, 9), (19, 15), (21, 19), (3, 19), (5, 15), (6, 9)], BR, 5, sep=None)
    c.line(5, 15, 19, 15, BR[0])
    c.line(4, 17, 20, 17, BR[3], only=True)
    c.ell(12, 20.5, 2.2, 2, 'dstone', sep=K)


@ic
def meteor(c):
    c.poly([(21, 2), (17, 4), (9, 9), (7, 16), (14, 17), (18, 11)], ['b22d2d', 'df3532', 'eb9661', 'fdd179'], 4)
    c.poly([(18, 6), (11, 11), (11, 14), (14, 13)], ['fdd179', 'fee1b8', 'fff3cf', 'ffffff'], 2, sep=None)
    c.ell(8.5, 15.5, 5.6, 5.4, 'dstone', sep=K)
    c.px([(7, 14), (10, 17), (9, 12)], '303843')


@ic
def shard(c):
    c.poly([(12, 2), (18, 9), (15, 21), (9, 21), (6, 9)], COP, 5, sep=None)
    c.line(12, 3, 11, 20, 'fee1b8')
    c.line(7, 9, 17, 9, 'fdd6a0')


@ic
def shield(c):
    c.poly([(12, 2), (20, 5), (19, 14), (12, 21), (5, 14), (4, 5)], NV, 4, sep=None)
    c.poly(
        [(12, 5), (17, 7), (16, 13), (12, 17), (8, 13), (7, 7)], ['234a8c', '2f66b5', '5aa0dc', 'a4e2f4'], 3, sep=NV[0]
    )


@ic
def wing(c):
    c.poly(
        [(3, 19), (4, 10), (10, 4), (21, 3), (18, 7), (20, 8), (16, 11), (17, 13), (12, 15), (12, 17), (7, 18)],
        ['6c81a1', 'bbc3d0', 'f1f6f0', 'ffffff'],
        4,
        sep=None,
    )
    c.line(5, 16, 14, 8, '6c81a1')
    c.line(7, 17, 14, 12, '6c81a1')


@ic
def heal(c):
    g = ['44702d', '819447', 'c5cf4d', 'f1f6f0']
    c.poly(
        [(9, 3), (15, 3), (15, 9), (21, 9), (21, 15), (15, 15), (15, 21), (9, 21), (9, 15), (3, 15), (3, 9), (9, 9)],
        g,
        3,
        sep=None,
    )


@ic
def mute(c):
    bell(c)
    c.line(3, 3, 21, 21, K)
    c.line(4, 3, 22, 21, 'ff5a5a')
    c.line(3, 4, 20, 21, 'ff5a5a')
    c.line(4, 2, 22, 20, K)


@ic
def heart(c):
    c.ell(8, 9, 5, 5, ['8f1f2a', 'c92f34', 'f0484a', 'ffb3a0'], sep=None)
    c.ell(16, 9, 5, 5, ['8f1f2a', 'c92f34', 'f0484a', 'ffb3a0'], sep=None)
    c.poly([(3, 10), (21, 10), (12, 20.5)], ['8f1f2a', 'c92f34', 'f0484a', 'f0484a'], 4, sep=None)
    c.px([(6, 7), (7, 6), (6, 6)], 'ffffff')


@ic
def coin(c):
    c.ell(12, 12, 8.6, 8.6, BR, sep=None)
    c.ell(12, 12, 5.6, 5.6, ['b9782f', 'e8b04a', 'fdd179', 'fff0b8'], sep=BR[0])
    c.flat([(12, 8), (14, 12), (12, 16), (10, 12)], BR[1])


@ic
def skull(c):
    c.ell(12, 10, 8, 7.4, 'cream', sep=None)
    c.poly([(8, 14), (16, 14), (16, 20), (8, 20)], 'cream', 2, sep=None)
    for k in (-1, 1):
        c.ell(12 + k * 3.4, 10.5, 2.3, 2.5, [K] * 4, sep=None)
    c.px([(12, 14)], K)
    for x in (10, 12, 14):
        c.line(x, 17, x, 20, 'a57855')


@ic
def clock(c):
    c.ell(12, 12, 9, 9, 'gold', sep=None)
    c.ell(12, 12, 6.8, 6.8, ['d5d6db', 'f1f6f0', 'ffffff', 'ffffff'], sep=K)
    c.line(12, 12, 12, 7, K)
    c.line(12, 12, 16, 13, 'df3532')


@ic
def target(c):
    c.ell(12, 12, 9.4, 9.4, 'red', sep=None)
    c.ell(12, 12, 6.4, 6.4, 'cream', sep=None)
    c.ell(12, 12, 3.6, 3.6, 'red', sep=None)
    c.px([(12, 12), (11, 11)], 'ffffff')


@ic
def play(c):
    c.poly([(6, 3), (20, 12), (6, 21)], 'green', 4, sep=None)


@ic
def book(c):
    c.poly([(3, 5), (12, 7), (21, 5), (21, 19), (12, 21), (3, 19)], 'wood', 2, sep=None)
    c.poly([(4.6, 4), (12, 6), (19.4, 4), (19.4, 16.6), (12, 19), (4.6, 16.6)], 'cream', 2, sep=K)
    c.line(12, 6, 12, 19, 'a57855')
    for y in (8, 11, 14):
        c.line(6, y, 10, y + 1, '7a5859')
        c.line(14, y + 1, 18, y, '7a5859')


@ic
def anvil(c):
    c.poly(
        [(2, 7), (8, 6), (21, 6), (20, 10), (15, 12), (15, 15), (18, 19), (6, 19), (9, 15), (9, 12), (5, 10)],
        NV,
        3,
        sep=None,
    )
    c.px([(15, 3), (18, 2), (12, 2)], 'fdd179')


@ic
def moon(c):
    c.ell(12, 12, 9, 9, ['8f1f2a', 'c92f34', 'f0484a', 'ffb3a0'], sep=None)
    c.px([(9, 9), (10, 9), (14, 14), (15, 14), (14, 15), (8, 15)], '8f1f2a')


@ic
def fog(c):
    for y, o in ((6, 1), (12, -1), (18, 2)):
        c.cap(5 + o, y, 17 + o, y, 2.1, 2.1, ['6c81a1', 'bbc3d0', 'f1f6f0', 'ffffff'], sep=None)


@ic
def storm(c):
    c.ell(8, 8, 5, 4.4, NV, sep=None)
    c.ell(15, 7, 6, 5, NV, sep=None)
    c.poly(
        [(13, 9), (8, 16), (11, 16), (9, 22), (16, 14), (13, 14), (16, 9)],
        ['b9782f', 'fdd179', 'fff0b8', 'ffffff'],
        1.5,
        sep=K,
    )


@ic
def cart(c):
    c.poly([(3, 8), (21, 8), (19, 16), (5, 16)], 'wood', 3, sep=None)
    c.poly([(4, 8), (8, 4), (12, 6), (16, 3), (20, 8)], BR, 2, sep=K)
    for x in (8, 16):
        c.ell(x, 18, 3.2, 3.2, 'leather', sep=K)


@ic
def star(c):
    c.poly(star_pts(12, 12.5, 10.4, 4.8), BR, 4, sep=None)


@ic
def star0(c):
    c.poly(star_pts(12, 12.5, 10.4, 4.8), ['1c2244', '2a3260', '38427a', '4a5590'], 4, sep=None)


@ic
def lock(c):
    for t in range(31, 64):
        x, y = math.cos(t / 10), math.sin(t / 10)
        c.px([(12 + x * 4.6, 9 + y * 5), (12 + x * 3.8, 9 + y * 4.2)], 'bbc3d0')
    c.poly([(5, 10), (19, 10), (19, 21), (5, 21)], BR, 3, sep=K)
    c.px([(12, 14), (12, 15), (12, 16), (12, 17), (11, 14), (13, 14)], K)


@ic
def snow(c):
    for a in (0, 60, 120):
        t = math.radians(a + 90)
        c.line(12 - math.cos(t) * 9, 12 - math.sin(t) * 9, 12 + math.cos(t) * 9, 12 + math.sin(t) * 9, 'a4e2f4')
    for a in range(0, 360, 60):
        t = math.radians(a + 90)
        x, y = 12 + math.cos(t) * 6, 12 + math.sin(t) * 6
        for k in (-0.9, 0.9):
            c.line(x, y, x + math.cos(t + k) * 3, y + math.sin(t + k) * 3, 'f1fbff')


@ic
def arrow(c):
    c.poly([(3, 9), (12, 9), (12, 4), (21, 12), (12, 20), (12, 15), (3, 15)], BR, 3, sep=None)


@ic
def pause(c):
    for x in (5, 14):
        c.poly([(x, 4), (x + 5, 4), (x + 5, 20), (x, 20)], NV, 2, sep=None)


@ic
def ff(c):
    for x in (3, 12):
        c.poly([(x, 4), (x + 9, 12), (x, 20)], NV, 3, sep=None)


@ic
def dagger(c):
    c.poly([(20, 3), (21, 6), (11, 15), (9, 13)], NV, 2, sep=None)
    c.line(6, 12, 12, 18, 'de9f47')
    c.line(7, 12, 12, 17, 'fdd179')
    c.cap(8, 16, 4, 20, 1.6, 1.8, 'red', sep=K)


@ic
def infinity(c):
    for k in (-1, 1):
        for t in range(88):
            for r, col in ((4.4, 'e8b04a'), (3.6, 'fdd179')):
                c.px([(12 + k * 4.6 + math.cos(t / 14) * r, 12 + math.sin(t / 14) * r * 1.05)], col)


@ic
def up(c):
    c.poly([(12, 3), (21, 12), (16, 12), (16, 21), (8, 21), (8, 12), (3, 12)], 'green', 3, sep=None)


@ic
def bolt(c):
    c.poly(
        [(14, 1), (5, 13), (11, 13), (8, 23), (19, 10), (13, 10), (17, 1)],
        ['5a8fdc', '8fc4ff', 'd8f0ff', 'ffffff'],
        3,
        sep=None,
    )


@ic
def pierce(c):
    c.line(2, 12, 18, 12, 'e08a52')
    c.line(2, 13, 18, 13, 'b55945')
    c.poly([(15, 7), (22, 12.5), (15, 18), (17, 12.5)], NV, 2, sep=K)
    for x in (7, 11):
        c.line(x, 6, x, 18, '6c81a1')


@ic
def blast(c):
    c.poly(star_pts(12, 12, 11, 6, 8), ['b22d2d', 'eb9661', 'fdd179', 'fff3cf'], 4, sep=None)
    c.ell(12, 12, 4, 4, ['fdd179', 'fff3cf', 'ffffff', 'ffffff'], sep=None)


@ic
def root(c):
    for k in (-1, 0, 1):
        c.cap(12, 5, 12 + k * 8, 20, 2.6, 1, 'wood', sep=K)
    c.ell(12, 5, 5, 3.6, 'wood', sep=K)


@ic
def note(c):
    t = ['2f7a5e', '4fb88c', '96f0c8', 'e8fff4']
    c.poly([(9, 4), (20, 2), (20, 7), (9, 9)], t, 3, sep=None)
    c.cap(9.5, 5, 9.5, 18, 1.2, 1.2, t, sep=K)
    c.cap(19, 4, 19, 16, 1.2, 1.2, t, sep=K)
    c.ell(7, 18.5, 3.6, 2.8, t, sep=K)
    c.ell(16.5, 16.5, 3.6, 2.8, t, sep=K)


@ic
def crown(c):
    c.poly([(2, 6), (7, 12), (12, 3), (17, 12), (22, 6), (20, 19), (4, 19)], BR, 5, sep=None)
    c.line(4, 18, 20, 18, BR[0])
    c.line(5, 16, 19, 16, BR[3])
    for x, y in ((3, 6), (12, 3), (21, 6)):
        c.ell(x, y, 1.6, 1.6, ['8f1f2a', 'c92f34', 'f0484a', 'ffb3a0'], sep=None)


fr = []
for n, fn in I.items():
    c = C(24)
    fn(c)
    fr.append(c.outline().img())
strip(fr).save(OUT + '/icons.png')
print('enum Icon { ' + ', '.join('I_' + n.upper() for n in I) + ' };')
if len(sys.argv) > 1:  # python tools/make_icons.py xem.png: to phong x3 de xem
    o = Image.new('RGBA', (24 * 3 * 12, 24 * 3 * 3), (30, 34, 60, 255))
    for i, f in enumerate(fr):
        o.alpha_composite(f.resize((72, 72), 0), (i % 12 * 72, i // 12 * 72))
    o.save(sys.argv[1])
