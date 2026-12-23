"""Tru moi: khung 70x130, 3 cap. <ten><cap>.png = 4 khung (xay, xay, ban, ban); _idle.png = 6 khung.

Dau no la anh rieng de xoay. python tools/make_towers.py xem.png: them mot to xem truoc."""

import math
import random
import sys

from pix import *

ST = ['405273', '6c81a1', '94a3bb', 'bbc3d0']
ICE = ['3a5fa8', '5aa0dc', 'a4e2f4', 'f1fbff']
COP = ['7a3b2e', 'b55945', 'e08a52', 'fdd6a0']
BR = ['8a5a2b', 'de9f47', 'fdd179', 'fff3cf']
DW = ['3d3333', '593e47', '734c44', '9a6a50']
WD = ['734c44', 'b55945', 'cd7a55', 'eb9661']


def patch(c, r=29):
    rnd = random.Random(7)
    for y in range(68, 130):
        for x in range(70):
            d = math.hypot((x - 35) / r, (y - 97) / (r * 0.98))
            if d < 0.9 or (d < 1.05 and random.Random((x // 2) * 131 + (y // 2) * 17).random() > (d - 0.86) * 4.5):
                c.px([(x, y)], 'eb9661' if d > 0.8 or rnd.random() > 0.35 else 'd9814f')


def bricks(c, x0, y0, x1, y1, st=ST, bh=5, bw=9, seed=1):
    r = random.Random(seed)
    s = c._grow
    m = np.zeros((c.h, c.w), bool)
    m[y0 : y1 + 1, x0 : x1 + 1] = True
    c.a[s(m) & ~m, :] = (*rgb(K), 255)
    c.a[m] = (*rgb(st[2]), 255)
    for j, y in enumerate(range(y0, y1 + 1, bh)):
        if y + bh - 1 <= y1:
            c.line(x0, y + bh - 1, x1, y + bh - 1, st[1])
        for x in range(x0 + (j % 2) * bw // 2, x1, bw):
            if x > x0:
                c.line(x, y, x, min(y + bh - 2, y1), st[1])
            if r.random() < 0.28:
                c.flat(
                    [
                        (x + 1, y),
                        (min(x + bw - 2, x1), y),
                        (min(x + bw - 2, x1), min(y + bh - 2, y1)),
                        (x + 1, min(y + bh - 2, y1)),
                    ],
                    st[r.choice([1, 3, 3])],
                )
            else:
                c.line(x + 1, y, min(x + bw - 3, x1), y, st[3])
    c.line(x0, y0, x0, y1, st[3])
    c.line(x1, y0, x1, y1, st[0])
    c.line(x1 - 1, y0, x1 - 1, y1, st[1])
    c.line(x0, y1, x1, y1, st[0])


def rocks(c, pts):
    for x, y, r in pts:
        c.ell(x, y, r * 1.25, r, ST, sep=K)


def crystal(c, x, y, w, h, lean=0.0, amb=0.0, ramp=ICE):
    """tinh the da mat: 3 mat phang sang-vua-toi"""
    top = (x + lean * h, y - h)
    L, M, Rr = (
        (x - w, y - h * 0.62 + lean * h * 0.6),
        (x - w * 0.15, y - h * 0.5 + lean * h * 0.5),
        (x + w, y - h * 0.66 + lean * h * 0.6),
    )
    b0, b1, b2 = (x - w * 0.7, y), (x, y + w * 0.3), (x + w * 0.7, y)
    k = min(3, 2 + (amb > 0.1))
    c.flat([top, L, b0, b1, b2, Rr], ramp[1], sep=K)
    c.flat([top, L, M], ramp[3])
    c.flat([L, b0, b1, M], ramp[k])
    c.flat([top, M, Rr], ramp[1] if amb <= 0.1 else ramp[2])
    c.flat([M, b1, b2, Rr], ramp[0] if amb <= 0.1 else ramp[1])
    c.line(*top, *M, ramp[3], only=True)
    c.line(*M, *b1, ramp[2], only=True)


def ice(lv, f, atk):
    c = C(70, 130)
    fl = math.sin(2 * math.pi * f / 6) * 1.6
    g = 0.3 if atk else 0
    if lv == 1:
        bricks(c, 17, 104, 53, 119)
        c.poly([(15, 98), (55, 98), (57, 104), (13, 104)], ST, 3, sep=K)
        crystal(c, 24, 100, 6, 24, -0.18, g)
        crystal(c, 47, 100, 6.5, 27, 0.16, g)
        crystal(c, 35, 102, 8.5, 42 + fl * 0.6, 0, g)
        rocks(c, [(16, 120, 4), (54, 121, 4.4), (40, 123, 3)])
    else:
        w = 19 if lv == 2 else 21
        top = 84 if lv == 2 else 78
        bricks(c, 35 - w, top + 14, 35 + w, 120)
        c.poly([(35 - w - 3, top + 8), (35 + w + 3, top + 8), (35 + w, top + 14), (35 - w, top + 14)], ST, 3, sep=K)
        c.poly(
            [(29, top + 22), (35, top + 16), (41, top + 22), (41, 119), (29, 119)],
            ['16204a', '1d2f63', '2c4a8c', '3a5fa8'],
            3,
            sep=K,
        )  # cua bang
        for i, y in enumerate(range(top + 25, 117, 6)):
            c.px([(34, y), (35, y + 1), (36, y)], 'a4e2f4' if (i + f) % 3 == 0 or atk else '5aa0dc')
        for k in (-1, 1):
            c.poly(
                [
                    (35 + k * (w - 1), top + 9),
                    (35 + k * (w + 3), top - 4),
                    (35 + k * (w + 1), top - 15),
                    (35 + k * (w - 4), top - 4),
                    (35 + k * (w - 7), top + 9),
                ],
                ST,
                3,
                sep=K,
            )
            crystal(c, 35 + k * (w - 2), 104, 3.6, 13, k * 0.2, g)
        crystal(c, 35, top + 3 + fl, 9 if lv == 2 else 11, 34 if lv == 2 else 44, 0, g)
        if lv == 3:
            for i in range(3):
                a = 2 * math.pi * (f / 6 / 3 + i / 3)
                x, y = 35 + math.cos(a) * 22, top - 20 + math.sin(a) * 5
                crystal(c, x, y + 4, 2.6, 9, 0, g)
            c.line(18, top + 11, 52, top + 11, '5aa0dc')
            c.px([(22 + i * 5, top + 10) for i in range(6)], 'a4e2f4')
        rocks(c, [(35 - w - 1, 121, 4), (35 + w + 1, 122, 4)])
    if atk:
        for i in range(7):
            a = i * 2 * math.pi / 7 + f * 0.4
            x, y = 35 + math.cos(a) * 18, (78 if lv == 1 else 62) + math.sin(a) * 18
            c.px([(x, y), (x + 1, y), (x, y + 1)], 'f1fbff')
    return c


def tesla(lv, f, atk):
    c = C(70, 130)
    base = 104 if lv < 3 else 102
    h = [34, 44, 54][lv - 1]
    w = [16, 18, 20][lv - 1]
    ty = base - h
    if lv == 3:
        for k in (-1, 1):
            c.cap(35 + k * 18, base + 2, 35 + k * 21, ty + 14, 3, 2, COP, sep=K)
            c.ell(35 + k * 21, ty + 11, 4.4, 4.4, BR, sep=K, amb=0.3 if atk else 0)
    bricks(c, 35 - w, base + 3, 35 + w, 120, seed=lv)
    c.poly(
        [(35 - w - 3, base - 3), (35 + w + 3, base - 3), (35 + w + 1, base + 3), (35 - w - 1, base + 3)], BR, 3, sep=K
    )
    c.poly([(30, 109), (40, 109), (40, 120), (30, 120)], ['1f1a2e', '303843', '405273', '6c81a1'], 2, sep=K)
    c.px([(33, 113), (34, 112), (34, 114), (35, 113), (36, 112), (36, 115), (35, 116)], 'fdd179')
    c.poly([(30, ty + 8), (40, ty + 8), (43, base - 3), (27, base - 3)], DW, 4, sep=K)
    n = 4 + lv
    for i in range(n):  # cuon dong
        y = base - 7 - i * (h - 14) / n
        r = 9.4 - i * 0.55 + lv * 0.5
        hot = atk or (f + i) % 6 == 0
        c.ell(35, y, r, 2.6, COP if not hot else ['b55945', 'e08a52', 'fdd6a0', 'fff3cf'], sep=K)
    R0 = [8, 9, 10.5][lv - 1]
    c.poly(
        [(35 - R0 * 0.8, ty + 6), (35 + R0 * 0.8, ty + 6), (35 + R0 * 0.5, ty + 10), (35 - R0 * 0.5, ty + 10)],
        BR,
        2,
        sep=K,
    )
    c.ell(
        35,
        ty,
        R0,
        R0,
        ['8a5a2b', 'de9f47', 'fdd179', 'fffbe8'] if not atk else ['6fb6ff', 'b9e2ff', 'f1fbff', 'ffffff'],
        sep=K,
        amb=0.35 if atk else 0,
    )
    if lv > 1:
        c.line(35 - R0, ty + 1, 35 + R0, ty + 1, '8a5a2b', only=True)
    rnd = random.Random(f * 7 + lv + (50 if atk else 0))
    for _ in range(5 if atk else (1 if f % 2 == 0 else 0)):  # tia nho quanh cau
        a = rnd.uniform(0, 6.28)
        x, y = 35 + math.cos(a) * R0, ty + math.sin(a) * R0
        for _ in range(4):
            nx, ny = x + math.cos(a) * 2.4 + rnd.uniform(-2, 2), y + math.sin(a) * 2.4 + rnd.uniform(-2, 2)
            c.line(x, y, nx, ny, 'b9e2ff')
            x, y = nx, ny
    rocks(c, [(35 - w - 1, 121, 3.6), (35 + w + 2, 121, 4)])
    return c


def ballista(lv, f, atk):
    c = C(70, 130)
    top = [92, 86, 80][lv - 1]
    if lv < 3:
        for x in (19, 51):
            c.cap(x, top + 4, x + (x - 35) * 0.12, 118, 3.2, 3.2, DW, sep=K)
        c.cap(19, 116, 50, top + 10, 1.8, 1.8, WD, sep=K)
        c.cap(51, 116, 20, top + 10, 1.8, 1.8, WD, sep=K)
        if lv == 2:
            bricks(c, 17, 110, 53, 120)
    else:
        bricks(c, 15, top + 8, 55, 120)
    c.poly([(9, top - 5), (61, top - 5), (61, top + 7), (9, top + 7)], WD, 2, sep=K)
    c.poly([(12, top - 14), (58, top - 14), (61, top - 5), (9, top - 5)], DW, 2, sep=K)
    for x in range(16, 60, 7):
        c.line(x, top - 13, x - 1, top - 6, '3d3333', only=True)
    for x in (13, 57):
        c.px([(x, top + 1), (x, top + 2)], 'fdd179')
    if lv >= 2:
        s = [0, 1, 1, 0, -1, -1][f]
        c.poly(
            [(28, top + 1), (42, top + 1), (42 + s * 0.5, top + 17), (35 + s, top + 22), (28 + s * 0.5, top + 17)],
            ['3a2a6b', '6a3fa0', '9a63cf', 'd7b3f5'],
            3,
            sep=K,
        )
        c.line(28, top + 2, 42, top + 2, 'fdd179')
        c.px([(35, top + 7), (34, top + 8), (36, top + 8), (35, top + 9), (35, top + 11), (35, top + 13)], 'fdd179')
    if lv == 3:
        for k in (-1, 1):
            c.poly(
                [
                    (35 + k * 18, top - 14),
                    (35 + k * 26, top - 14),
                    (35 + k * 26, top - 22),
                    (35 + k * 22, top - 19),
                    (35 + k * 18, top - 22),
                ],
                ST,
                2,
                sep=K,
            )
    c.ell(35, top - 10, 8, 4, ['303843', '405273', '6c81a1', 'bbc3d0'], sep=K)
    rocks(c, [(14, 121, 3.4), (56, 120, 3.8)])
    return c


def bow(lv, fired):
    """dau no 72x72 huong sang PHAI, tam xoay (30,36)"""
    c = C(72)
    L = [15, 18, 21][lv - 1]
    b = 3 if fired else 0
    m = ['303843', '6c81a1', '94a3bb', 'f1f6f0'] if lv > 1 else WD
    for k in (-1, 1):
        c.cap(44, 36, 41 - b, 36 + k * L * 0.6, 3.2, 2.6, m, sep=K)
        c.cap(41 - b, 36 + k * L * 0.6, 33 - b * 1.4, 36 + k * L, 2.4, 1.4, m, sep=K)
        nx = 44 - 6 if fired else 20
        c.line(33 - b * 1.4, 36 + k * (L - 1), nx, 36, 'fee1b8')
    c.poly([(12, 32.5), (50, 33), (50, 39), (12, 39.5)], WD if lv < 3 else DW, 2.5, sep=K)
    c.line(14, 36, 50, 36, '3d3333', only=True)
    c.poly([(8, 31), (15, 31), (15, 41), (8, 41)], ['303843', '6c81a1', '94a3bb', 'f1f6f0'], 2, sep=K)
    c.ell(30, 36, 3.4, 3.4, BR, sep=K)
    if not fired:
        c.line(20, 35, 56, 35, 'fdd6a0')
        c.line(20, 36, 56, 36, 'b55945')
        c.flat([(54, 32), (63, 35.5), (54, 39)], 'f1f6f0', sep=K)
    if lv == 3:
        for x in (18, 24, 38, 45):
            c.line(x, 33, x, 39, 'fdd179', only=True)
    return c.outline().img()


def with_ground(c):
    c.outline()
    o = C(70, 130)
    patch(o)
    o.paste(c.img())
    return o.img()


def build_frame(c, k):
    c.outline()
    a = c.a.copy()
    cut = int(122 - (122 - 40) * k)
    a[:cut] = 0
    o = C(70, 130)
    patch(o)
    t = C(70, 130)
    t.a = a
    for x in (14, 55):
        t.cap(x, 121, x, cut - 8, 1.6, 1.6, WD, sep=K)
    for y in range(cut - 2, 118, 15):
        t.cap(12, y, 57, y + (3 if y % 2 else -3), 1.4, 1.4, WD, sep=K)
    rnd = random.Random(int(k * 10))
    for _ in range(9):
        t.ell(
            rnd.uniform(8, 62),
            rnd.uniform(112, 124),
            rnd.uniform(2, 4.5),
            rnd.uniform(1.6, 3.4),
            ['b55945', 'd9814f', 'f2b888', 'fee1b8'],
            sep=None,
        )
    t.outline()
    o.paste(t.img())
    return o.img()


def main():
    for n, fn in dict(ice=ice, tesla=tesla, ballista=ballista).items():
        for lv in (1, 2, 3):
            strip(
                [
                    build_frame(fn(lv, 0, False), 0.3),
                    build_frame(fn(lv, 0, False), 0.62),
                    with_ground(fn(lv, 1, True)),
                    with_ground(fn(lv, 4, True)),
                ]
            ).save(f'{OUT}/{n}{lv}.png')
            strip([with_ground(fn(lv, f, False)) for f in range(6)]).save(f'{OUT}/{n}{lv}_idle.png')
    for lv in (1, 2, 3):
        strip([bow(lv, False), bow(lv, True)]).save(f'{OUT}/bow{lv}.png')
    # mui ten cua tru Cung
    a = Image.new('RGBA', (34, 11))
    d = ImageDraw.Draw(a)
    k = (12, 15, 42, 255)
    d.rectangle((3, 4, 28, 6), fill=k)
    d.polygon([(23, 0), (33, 5), (23, 10)], fill=k)
    d.polygon([(0, 1), (6, 1), (9, 5), (6, 9), (0, 9), (3, 5)], fill=k)
    d.line((5, 5, 26, 5), fill=(165, 120, 85, 255))
    d.polygon([(25, 2), (31, 5), (25, 8)], fill=(241, 246, 240, 255))
    d.line((25, 7, 28, 6), fill=(108, 129, 161, 255))
    d.line((2, 2, 6, 2), fill=(223, 53, 50, 255))
    d.line((2, 8, 6, 8), fill=(178, 45, 45, 255))
    a.save(f'{OUT}/shot_arrow.png')


def sheet(path):
    o = Image.new('RGBA', (1500, 1180), (146, 160, 74, 255))
    z = 2

    def put(im, x, y):
        o.alpha_composite(im.resize((im.width * z, im.height * z), 0), (x, y))

    A = os.path.join(OUT, '..')
    for i, lv in enumerate((1, 2, 3)):
        for j, n in enumerate(('ice', 'tesla', 'ballista')):
            im = Image.open(f'{OUT}/{n}{lv}.png')
            idl = Image.open(f'{OUT}/{n}{lv}_idle.png')
            if n == 'ballista':
                b = Image.open(f'{OUT}/bow{lv}.png')
                for q, (src, ox) in enumerate(((im, 140), (idl, 0))):
                    im2 = src.copy()
                    im2.alpha_composite(
                        b.crop((72 - 72 * q, 0, 144 - 72 * q, 72)).rotate(25), (ox, [92, 86, 80][lv - 1] - 10 - 36)
                    )
                    im, idl = (im2, idl) if q == 0 else (im, im2)
            x = j * 500
            put(im.crop((0, 0, 210, 130)), x, i * 265)
            put(idl.crop((0, 0, 70, 130)), x + 370, i * 265)
    put(Image.open(f'{A}/4_idle.png').convert('RGBA').crop((0, 0, 210, 130)), 0, 800)
    put(Image.open(f'{A}/7_idle.png').crop((0, 0, 210, 130)), 500, 800)
    put(Image.open(f'{A}/2_idle.png').convert('RGBA').crop((0, 0, 210, 130)), 1000, 800)
    o.save(path)


if __name__ == '__main__':
    main()
    if len(sys.argv) > 1:
        sheet(sys.argv[1])
