"""Hai map chien tranh hien dai: MAP_7 Tien Don, MAP_8 Cang Dem -> bg_*.png, top_*.png, thumb_*.png, Tower/data/map7|8.txt.

Khac make_maps.py: dat vat truoc roi suy ra o chan (o bi vat hoac mat nuoc che > 10% thi chan), nen hinh va luoi luon khop.
Hinh dang theo anh trong r2/ref: hesco1-3, base2, trench1-2, tunnel1-2, radar1, tank1, container1, crane1-2."""

import math
import random
import sys

from pix import *
from make_maps import T, W, H, Scene, noise, pathdist, setts, water, ripples, rock, belltower, gate, barrel, np

SK = ['7a5f3e', 'a98a5a', 'd2b57e', 'f0dcae']
SD = ['5c4630', '8f7048', 'c4a066', 'ecd29a']
CO = ['4d5260', '757b88', 'a2a7b0', 'd0d3d6']
GM = ['1c2233', '39445a', '64728c', 'a9b6cb']
OD = ['3b4530', '59674a', '7f8f66', 'aab98a']
LIT = ['de9f47', 'fdd179', 'fff3cf', 'ffffff']


# ------------------------------------------------------------------ vat
def bag(c, x, y, w=6.4, h=3.5, a=0):
    c.ell(x, y, w, h, SK, ang=a, sep='4a3826')


def bagwall(n, rows=3):
    c = C(n * 11 + 8, rows * 6 + 10)
    for j in range(rows):
        for i in range(n - j % 2):
            bag(c, 9 + i * 11 + (j % 2) * 5.5, c.h - 6 - j * 5.6)
    return c.outline().img()


def hesco(n, wire=True, seed=0):
    """day ro da: moi ro 22 rong, luoi thep o vuong, cat day tren mieng"""
    c = C(n * 22 + 6, 50)
    r = random.Random(seed)
    for i in range(n):
        x = 3 + i * 22
        c.poly([(x, 20), (x + 21, 20), (x + 21, 46), (x, 46)], ['6b5236', '9c7f55', 'bfa273', 'dcc496'], 3, sep='4a3826')
        for k in range(4, 21, 4):
            c.line(x + k, 21, x + k, 45, '8a6d47', only=True)
        for y in range(25, 46, 5):
            c.line(x + 1, y, x + 20, y, '8a6d47', only=True)
            c.line(x + 1, y + 1, x + 19, y + 1, 'd2b98a', only=True)
        c.ell(x + 10.5, 19, 11, 4.6, SK, sep='4a3826')
        for _ in range(6):
            c.px([(x + r.randint(3, 18), 18 + r.randint(-2, 2))], r.choice(['8f7048', 'fff0cc']))
    if wire:  # day kem gai: vong noi tiep
        for i in range(n * 3):
            cx = 6 + i * 7.4
            for k in range(26):
                a = k * math.pi / 13
                c.px([(cx + math.cos(a) * 5, 9 + math.sin(a) * 5.6)], '64728c' if k % 3 else 'd0d3d6')
    return c.outline().img()


def tent(ramp=None, w=96, seed=0):
    ramp = ramp or ['5c4630', '8f7048', 'c4a066', 'ecd29a']
    c = C(w + 8, 62)
    x0, x1 = 4, w + 3
    c.poly([(x0 + 4, 36), (x1 - 4, 36), (x1 - 2, 56), (x0 + 2, 56)], ramp, 3, sep=None)  # vach duoi
    c.poly([(x0 + 14, 10), (x1 - 14, 10), (x1, 38), (x0, 38)], ramp, 6, sep=ramp[0], amb=0.12)  # mai
    for k in range(1, 5):
        a = k / 5
        c.line(x0 + 14 + (w - 29) * a, 11, x0 + (w - 1) * a, 37, ramp[1], only=True)
    c.line(x0 + 14, 10, x1 - 14, 10, ramp[3], only=True)
    cx = (x0 + x1) / 2
    c.poly([(cx - 9, 56), (cx - 7, 38), (cx + 7, 38), (cx + 9, 56)], ['1a1420', '2a2030', '3d3033', '5c4630'], 2, sep=K)
    c.poly([(cx - 9, 56), (cx - 7, 38), (cx - 2, 38), (cx - 6, 56)], ramp, 1, sep=K)
    for k in (-1, 1):
        x = cx + k * w * 0.3
        c.poly([(x - 6, 42), (x + 6, 42), (x + 6, 49), (x - 6, 49)], LIT, 1, sep=ramp[0], amb=0.2)
        c.line(x, 42, x, 49, ramp[1])
        c.line(cx + k * (w / 2 - 1), 38, cx + k * (w / 2 + 3), 57, 'd0d3d6')
    return c.outline().img()


def watchtower():
    c = C(58, 118)
    for k in (-1, 1):
        c.cap(29 + k * 20, 112, 29 + k * 14, 52, 2.6, 2.2, 'wood', sep=K)
    for i in range(3):
        y = 104 - i * 17
        w0, w1 = 19 - i * 1.8, 17.4 - i * 1.8
        c.line(29 - w0, y, 29 + w1, y - 15, '734c44')
        c.line(29 + w0, y, 29 - w1, y - 15, '734c44')
        c.line(29 - w0, y + 1, 29 + w1, y - 14, 'a57855')
    c.poly([(9, 34), (49, 34), (51, 54), (7, 54)], SK, 3, sep=K)
    for j in range(3):
        for i in range(4 - j % 2):
            bag(c, 13.5 + i * 10.6 + (j % 2) * 5.3, 50.5 - j * 6, 6, 3.4)
    c.poly([(13, 18), (45, 18), (45, 34), (13, 34)], ['1a1420', '2a2030', '3d3033', '5c4630'], 2, sep=K)
    for x in (12, 46):
        c.cap(x, 36, x, 16, 1.7, 1.7, 'wood', sep=K)
    c.poly([(29, 2), (54, 15), (52, 20), (6, 20), (4, 15)], ['3b4530', '59674a', '7f8f66', 'aab98a'], 4, sep=K)
    c.line(6, 19, 52, 19, '3b4530', only=True)
    c.ell(37, 27, 5, 5, LIT, sep=K, amb=0.4)  # den pha
    return c.outline().img()


def radar():
    """xe keo ra da: than hom, tam ang ten dung nghieng, chan chong"""
    c = C(64, 78)
    for x in (12, 50):
        c.cap(x, 58, x, 72, 1.6, 1.6, GM, sep=K)
        c.ell(x, 73, 3.6, 1.8, GM, sep=K)
    c.ell(24, 68, 6.4, 6.4, ['14161f', '1c2233', '39445a', '64728c'], sep=K)
    c.ell(24, 68, 2.4, 2.4, CO, sep=K)
    c.poly([(9, 48), (54, 48), (56, 65), (8, 65)], OD, 4, sep=K)
    c.poly([(36, 51), (51, 51), (51, 61), (36, 61)], OD, 1.5, sep='3b4530')
    c.px([(39, 54), (42, 54), (45, 54)], '8fd6f2')
    c.poly([(24, 38), (40, 38), (42, 49), (22, 49)], GM, 3, sep=K)
    c.poly([(16, 6), (46, 3), (51, 37), (19, 41)], OD, 3, sep=K)
    for i in range(1, 5):
        c.line(16 + i * 0.7, 6 + i * 7, 46 + i, 3 + i * 6.8, '3b4530', only=True)
    for i in range(1, 4):
        c.line(16 + i * 7.5, 5, 19 + i * 8, 40, '59674a', only=True)
    c.cap(56, 57, 63, 62, 1.4, 1.2, GM, sep=K)
    return c.outline().img()


def wreck():
    """xe xich chay den: thap phao lech, nong chuc xuong, xich dut"""
    c = C(98, 56)
    bk = ['1a1a24', '33303a', '55484a', '80685a']
    c.cap(16, 46, 80, 46, 7, 7, ['14161f', '22222e', '39343c', '5a4c48'], sep=None)
    for i in range(6):
        c.ell(18 + i * 12, 46, 4.8, 4.8, bk, sep=K)
        c.ell(18 + i * 12, 46, 1.6, 1.6, ['7d3b2a', 'a5532f', 'c9743c', 'e8a05a'], sep=None)
    c.poly([(6, 30), (86, 28), (93, 36), (90, 42), (8, 43), (3, 36)], bk, 4, sep=K)
    c.poly([(30, 13), (60, 17), (66, 28), (34, 29), (25, 22)], bk, 5, sep=K)
    c.cap(63, 23, 92, 31, 2.4, 2, bk, sep=K)
    c.ell(41, 15, 5, 2.4, ['0c0f2a'] * 4, sep='80685a')
    for x, y in ((14, 34), (47, 24), (72, 33), (35, 36), (58, 35)):
        c.ell(x, y, 4, 2, ['7d3b2a', '9a4a2c', 'b5613a', 'c9743c'], sep=None)
    c.cap(84, 52, 96, 52, 2.2, 2, ['14161f', '22222e', '39343c', '5a4c48'], sep=K)
    c.poly([(16, 30), (22, 24), (25, 30)], ['b22d2d', 'eb7a30', 'fdd179', 'fff3cf'], 2, sep=None)  # con chay
    return c.outline().img()


def crates(seed=0):
    c = C(34, 36)
    for x, y, w, h in ((3, 18, 17, 14), (17, 20, 14, 12), (8, 6, 16, 13)):
        c.poly([(x, y), (x + w, y), (x + w, y + h), (x, y + h)], OD if seed % 2 == 0 else 'wood', 2, sep=K)
        c.line(x + 1, y + 4, x + w - 1, y + 4, '3b4530' if seed % 2 == 0 else '734c44', only=True)
        c.px([(x + w / 2, y + 7), (x + w / 2 + 1, y + 7), (x + w / 2, y + 8), (x + w / 2 + 1, y + 8)], 'fdd179')
    return c.outline().img()


def drums(seed=0):
    c = C(34, 34)
    cols = [['6b1f2c', 'a2342f', 'd4553c', 'f0976a'], ['24507a', '3a78a8', '62a5cc', 'a8d8ec'], OD, ['8a5a22', 'c98a35', 'eab64e', 'fce49a']]
    for i, (x, y) in enumerate(((18, 9), (8, 14), (25, 15))):
        rp = cols[(seed + i) % 4]
        c.poly([(x - 5, y), (x + 5, y), (x + 5, y + 14), (x - 5, y + 14)], rp, 4, sep=K)
        c.line(x - 5, y + 5, x + 5, y + 5, rp[0], only=True)
        c.line(x - 5, y + 10, x + 5, y + 10, rp[0], only=True)
        c.ell(x, y, 5, 2.3, rp, sep=K, amb=0.25)
    return c.outline().img()


def barrier(n=1, stripe=False):
    c = C(n * 28 + 4, 24)
    for i in range(n):
        x = 2 + i * 28
        c.poly([(x + 5, 4), (x + 22, 4), (x + 23, 13), (x + 27, 20), (x, 20), (x + 4, 13)], CO, 3, sep=K)
        c.line(x + 6, 4, x + 21, 4, 'eef0f2', only=True)
        if stripe:
            for k in range(3):
                c.poly([(x + 6 + k * 6, 11), (x + 9 + k * 6, 6), (x + 11 + k * 6, 6), (x + 8 + k * 6, 11)], ['b22d2d', 'df4a3c', 'df4a3c', 'f59a78'], 1, sep=None)
    return c.outline().img()


def flood(h=72, two=True):
    """cot den pha: hai chao"""
    c = C(40, h + 8)
    c.cap(20, h + 3, 20, 12, 1.8, 1.3, GM, sep=None)
    c.ell(20, h + 3, 5, 2.4, CO, sep=K)
    c.line(9, 12, 31, 12, '64728c')
    for k in (-1, 1) if two else (1,):
        x = 20 + k * 9
        c.poly([(x - 6, 6), (x + 6, 6), (x + 5, 14), (x - 5, 14)], GM, 2, sep=K)
        c.poly([(x - 5, 13), (x + 5, 13), (x + 6, 17), (x - 6, 17)], LIT, 1, sep=K, amb=0.4)
    return c.outline().img()


def tires():
    c = C(30, 28)
    tr = ['14161f', '262a38', '454b5c', '6d7486']
    for x, y in ((9, 19), (20, 20), (14, 11)):
        c.ell(x, y + 3, 7.4, 4, tr, sep=K)
        c.ell(x, y, 7.4, 4, tr, sep=K)
        c.ell(x, y, 3.2, 1.6, ['0c0f2a'] * 4, sep=None)
    return c.outline().img()


def tunnel():
    """nap ham be tong 176x112: mai phu dat + bao cat, hai dau cong vat cheo; duong chay ngang ben duoi"""
    c = C(188, 118)
    earth = ['6b5236', '9c7a4e', 'c49a62', 'e2bf86']
    c.poly([(16, 26), (30, 12), (154, 12), (168, 26), (170, 66), (14, 66)], earth, 12, sep=None)  # u dat tren mai
    n = noise(188, 118, 7, 5)
    m = c.a[..., 3] > 0
    for lim, col in ((0.72, 'd8b47c'), (0.84, 'eed3a0')):
        c.a[m & (n > lim), :3] = rgb(col)
    c.a[m & (n < 0.2), :3] = rgb('a07e50')
    c.poly([(6, 58), (178, 58), (180, 72), (4, 72)], CO, 3, sep=K)  # dam be tong
    c.line(8, 60, 176, 60, 'eef0f2', only=True)
    c.poly([(8, 72), (176, 72), (180, 110), (4, 110)], ['3c414e', '646a77', '8b909b', 'b4b8bf'], 3, sep=K)  # vach nam
    for i in range(1, 7):
        x = 8 + i * 24
        c.line(x, 73, x, 108, '4d5260', only=True)
        c.line(x + 1, 73, x + 1, 108, 'a2a7b0', only=True)
        for y in (78, 102):
            c.px([(x - 11, y), (x - 13, y)], '4d5260')
    for i in range(9):  # vach canh bao tren dam
        x = 22 + i * 16
        c.poly([(x, 70), (x + 5, 62), (x + 10, 62), (x + 5, 70)], ['b9782f', 'e8b04a', 'fdd179', 'fff3cf'], 1, sep=None)
    for x, w in ((24, 5), (92, 6), (150, 4)):  # vet ri
        for k in range(w):
            c.line(x + k * 2, 74, x + k * 2, 74 + 6 + (k * 7) % 13, '6d5f5c', only=True)
    for k in (-1, 1):  # hai cong: mat cat dau ham quay ra trai / phai
        x = 92 + k * 84
        c.poly([(x - 7, 40), (x + 7, 40), (x + 8, 112), (x - 8, 112)], CO, 4, sep=K)
        c.line(x - 6, 41, x + 6, 41, 'eef0f2', only=True)
        for y in (56, 72, 88, 102):
            c.line(x - 7, y, x + 7, y, '757b88', only=True)
        c.ell(x, 49, 3, 3, ['8f1f2a', 'c92f34', 'f0484a', 'ffb3a0'], sep=K)
    for j in range(2):
        for i in range(11 - j):
            bag(c, 34 + i * 11.6 + j * 5.8, 56 - j * 6 + (i % 3) * 0.4, 6.8, 3.7)
    c.cap(120, 30, 120, 8, 2.6, 2.2, GM, sep=K)  # ong thong hoi
    c.ell(120, 7, 6, 2.6, GM, sep=K)
    return c.outline().img()


CTN = {
    'rust': ['5a2230', '8f3a34', 'c05a40', 'e08a62'],
    'sea': ['1f3f68', '2f6590', '4f92b4', '8cc8d8'],
    'must': ['7a4f22', 'b17f30', 'dcae4a', 'f6dc8c'],
    'moss': ['22463f', '35705a', '5a9a72', '9cc894'],
    'pale': ['555c72', '848da2', 'b4bccb', 'e2e7ee'],
    'plum': ['3f2c55', '644a80', '9070aa', 'c2a4d2'],
}


def ctn(c, x, y, w, h, d, rp, end=False, logo=0):
    """mot thung hang: mat truoc (x, y)-(x+w, y+h), mat tren lui len d"""
    c.poly([(x + 2, y - d), (x + w - 1, y - d), (x + w, y), (x, y)], [rp[1], rp[2], rp[3], rp[3]], 1.5, sep=K)
    if not end:
        for k in range(6, int(w), 9):
            c.line(x + k, y - d + 1, x + k, y - 1, rp[2], only=True)
    else:
        for k in range(3, int(d), 6):
            c.line(x + 2, y - k, x + w - 2, y - k, rp[2], only=True)
    c.poly([(x, y), (x + w, y), (x + w, y + h), (x, y + h)], [rp[0], rp[1], rp[2], rp[2]], 1.5, sep=K)
    if end:  # cua hau: hai canh, bon thanh khoa
        c.line(x + w / 2, y + 1, x + w / 2, y + h - 1, rp[0])
        for k in (0.18, 0.38, 0.64, 0.84):
            c.line(x + w * k, y + 2, x + w * k, y + h - 2, rp[3])
            c.px([(x + w * k + 1, y + h * 0.55)], 'fff3cf')
    else:
        for k in range(3, int(w) - 1, 4):
            c.line(x + k, y + 3, x + k, y + h - 3, rp[1])
            c.line(x + k + 1, y + 3, x + k + 1, y + h - 3, rp[3] if k % 8 == 3 else rp[2])
        if logo:  # mang son hinh hoc, khong chu
            c.flat([(x + 8, y + 7), (x + 8 + logo, y + 7), (x + 4 + logo, y + h - 7), (x + 4, y + h - 7)], rp[3])
            c.flat([(x + 14 + logo, y + 7), (x + 20 + logo, y + 7), (x + 16 + logo, y + h - 7), (x + 10 + logo, y + h - 7)], rp[3])
    c.line(x, y + h - 1, x + w, y + h - 1, rp[0], only=True)
    for X in (x, x + w - 1):
        c.px([(X, y + 1), (X + 1, y + 1), (X, y + h - 2), (X + 1, y + h - 2)], K)


def stack(rows, w=88, h=25, d=26, seed=0, end=False):
    """chong thung: rows = danh sach mau tu duoi len"""
    n = len(rows)
    c = C(w + 14, n * h + d + 10)
    r = random.Random(seed)
    for i, k in enumerate(rows):
        ctn(c, 5 + (r.randint(-2, 2) if i else 0), c.h - 5 - (i + 1) * h, w, h, d if i == n - 1 else 5, CTN[k], end, r.choice((0, 12, 20)))
    return c.outline().img()


def crane(col, span=104, h=128, trolley=0.5):
    """can truc gian: hai chan chu A, dam gian tam giac, xe con treo moc"""
    c = C(span + 46, h + 10)
    x0, x1, y = 20, span + 25, 30
    for x in (x0, x1):
        for k in (-1, 1):
            c.cap(x + k * 9, h + 3, x + k * 3, y + 8, 3, 2.6, col, sep=K)
        for q in (0.35, 0.68):
            yy = y + 8 + (h - y - 5) * q
            c.line(x - 3 - 6 * q, yy, x + 3 + 6 * q, yy, col[2])
            c.line(x - 3 - 6 * q, yy + 1, x + 3 + 6 * q, yy + 1, col[0])
        c.poly([(x - 14, h - 1), (x + 14, h - 1), (x + 14, h + 6), (x - 14, h + 6)], col, 2, sep=K)
        for k in (-9, 0, 9):
            c.ell(x + k, h + 6, 2.8, 2.6, GM, sep=K)
    a, b = x0 - 14, x1 + 16
    c.cap(a, y - 13, b, y - 13, 1.5, 1.5, col, sep=K)
    n = 9
    for i in range(n):
        p, q = a + (b - a) * i / n, a + (b - a) * (i + 1) / n
        m = (p + q) / 2
        for X, Y in ((p, m), (q, m)):
            c.line(X, y, Y, y - 13, col[1])
            c.line(X + 1, y, Y + 1, y - 13, col[2])
    c.poly([(a - 2, y - 2), (b + 2, y - 2), (b + 2, y + 8), (a - 2, y + 8)], col, 3, sep=K)
    c.line(a, y + 6, b, y + 6, col[0], only=True)
    for i in range(5):
        X = a + 14 + i * (b - a - 28) / 4
        c.px([(X, y + 3), (X + 1, y + 3)], 'fff3cf')
    X = a + (b - a) * trolley
    c.poly([(X - 11, y - 8), (X + 11, y - 8), (X + 11, y + 4), (X - 11, y + 4)], CTN['pale'], 2, sep=K)
    c.poly([(X + 6, y + 8), (X + 18, y + 8), (X + 16, y + 19), (X + 6, y + 19)], ['24507a', '3f8fc4', '8fd6f2', 'f1fbff'], 2, sep=K)
    for k in (-6, 3):
        c.line(X + k, y + 5, X + k, y + 26, 'a9b6cb')
    c.poly([(X - 11, y + 26), (X + 8, y + 26), (X + 8, y + 30), (X - 11, y + 30)], ['7a4f22', 'b17f30', 'dcae4a', 'f6dc8c'], 1, sep=K)
    c.px([(x0, y - 17), (x1, y - 17), (x0, y - 16), (x1, y - 16)], 'ff5a4a')
    return c.outline().img()


def bollard():
    c = C(18, 20)
    c.cap(9, 15, 9, 7, 3.6, 4.4, ['7a4f22', 'b17f30', 'dcae4a', 'f6dc8c'], sep=None)
    c.ell(9, 5.4, 5.6, 2.8, GM, sep=K)
    c.ell(9, 16, 6, 2.4, GM, sep=K)
    return c.outline().img()


def pallets():
    c = C(32, 26)
    for j in range(4):
        y = 20 - j * 4.6
        c.poly([(3 + j % 2, y - 3), (28 + j % 2, y - 3), (28 + j % 2, y), (3 + j % 2, y)], 'wood', 1, sep=K)
        for x in (5, 15, 25):
            c.px([(x, y + 1), (x + 1, y + 1)], '3d3333')
    c.poly([(5, 2), (27, 2), (29, 6), (3, 6)], ['734c44', 'a57855', 'c89a6c', 'e8c08c'], 1, sep=K)
    return c.outline().img()


def spool():
    c = C(32, 30)
    c.ell(20, 15, 7, 11.5, 'wood', sep=None)
    c.poly([(11, 7), (20, 7), (20, 23), (11, 23)], ['1c2233', '39445a', '64728c', '8f9db4'], 5, sep=K)
    for x in (13, 16, 19):
        c.line(x, 8, x, 22, '1c2233', only=True)
    c.ell(10, 15, 7, 11.5, 'wood', sep=K)
    c.ell(10, 15, 2.4, 3.6, ['3d3333'] * 4, sep=K)
    c.line(10, 5, 10, 11, '734c44')
    c.line(10, 19, 10, 25, '734c44')
    return c.outline().img()


# ------------------------------------------------------------------ canh
class Field(Scene):
    def __init__(s, t):
        s.t = t
        s.r = random.Random(t['seed'])
        s.d = pathdist(t['wp'])
        s.items, s.lights, s.used = [], [], set()
        s.tops, s.zones = [], []
        s.paint = np.zeros((H, W), bool)
        s.mark = np.zeros((H, W), bool)  # che o nhung khong ve vao nen (nam o lop phu)
        a = np.zeros((H, W, 4), np.uint8)
        a[..., 3] = 255
        s.c = C(W, H)
        s.c.a = a
        s.road = np.array([[s.d[i * T + 15, j * T + 15] < 30 for j in range(32)] for i in range(18)])
        s.grid = [''.join('p' if v else 'x' for v in q) for q in s.road]  # cho cells()/tile() cua Scene

    def ground(s, ramp, seed, cell=46, lo=0.28, k=0.44):
        n = noise(W, H, cell, seed) * 0.55 + noise(W, H, 17, seed + 1) * 0.3 + noise(W, H, 5, seed + 2) * 0.15
        s.c.a[..., :3] = np.array([rgb(c) for c in ramp], np.uint8)[np.clip(((n - lo) / k * len(ramp)).astype(int), 0, len(ramp) - 1)]

    def asphalt(s, ramp, edge, dash, wob=3.0, line=None):
        w = (noise(W, H, 8, 91) - 0.5) * wob * 2
        e = s.d + w
        s.e = e
        rd = e < 29.5
        n = noise(W, H, 13, 7) * 0.5 + noise(W, H, 3, 8) * 0.5
        s.c.a[(e >= 29.5) & (e < 32), :3] = rgb(edge[0])
        s.c.a[(e >= 32) & (e < 34) & (noise(W, H, 4, 5) > 0.4), :3] = rgb(edge[1])
        s.c.a[rd, :3] = np.array([rgb(c) for c in ramp], np.uint8)[np.clip((n * 5 - 0.6).astype(int), 0, 3)][rd]
        if line:
            s.c.a[(s.d > 24.5) & (s.d < 26.5) & rd & (noise(W, H, 5, 12) > 0.25), :3] = rgb(line)
        wp = s.t['wp']
        for (r0, c0), (r1, c1) in zip(wp, wp[1:]):  # vach dut giua duong
            x0, y0, x1, y1 = (c0 + 0.5) * T, (r0 + 0.5) * T, (c1 + 0.5) * T, (r1 + 0.5) * T
            L = abs(x1 - x0) + abs(y1 - y0)
            ux, uy = (x1 - x0) / L, (y1 - y0) / L
            for q in range(26, int(L) - 24, 22):
                for k in range(11):
                    for b in (0, 1):
                        X, Y = int(x0 + ux * (q + k) + abs(uy) * b), int(y0 + uy * (q + k) + abs(ux) * b)
                        if 0 <= X < W and 0 <= Y < H and s.r.random() > 0.12:
                            s.c.a[Y, X, :3] = rgb(dash)
        for _ in range(26):  # vet nut
            x, y = s.r.randrange(W), s.r.randrange(H)
            if s.d[y, x] > 22:
                continue
            for _ in range(s.r.randint(8, 20)):
                x, y = x + s.r.choice((-1, 0, 1, 1)), y + s.r.choice((-1, 0, 1))
                if 0 <= x < W and 0 <= y < H and s.d[y, x] < 27:
                    s.c.a[y, x, :3] = rgb(ramp[0])

    def lay(s, im, cx, by, sh=1.0, lamps=()):
        s.put(im, cx, by, sh, lamps, True)

    def free(s, i, j, w=1, m=33):
        return all(0 <= j + k < 32 and 0 <= i < 18 and (i, j + k) not in s.used and s.d[i * T + 15, (j + k) * T + 15] > m for k in range(w))

    def write(s, name, mid, file):
        s.finish(name)
        over = np.zeros((H, W), bool)
        for by, im, cx, sh in s.items:
            a = np.asarray(im)[..., 3] > 0
            x0, y0 = int(cx - im.width / 2), int(by - im.getbbox()[3])
            X0, Y0, X1, Y1 = max(0, x0), max(0, y0), min(W, x0 + im.width), min(H, y0 + im.height)
            if X1 > X0 and Y1 > Y0:
                over[Y0:Y1, X0:X1] |= a[Y0 - y0 : Y1 - y0, X0 - x0 : X1 - x0]
        occ = over | s.paint | s.mark
        grid = [[1 if s.road[i, j] else 64 if occ[i * T : i * T + T, j * T : j * T + T].mean() > 0.1 else 0 for j in range(32)] for i in range(18)]
        t = s.t
        Image.open(f'{OUT}/bg_{name}.png')
        with open(f'{ROOT}/Tower/data/{file}.txt', 'w', newline='\n') as f:
            f.write(f'[{mid}]\nlayout\n' + '\n'.join(' '.join(map(str, q)) for q in grid) + '\nendlayout\n')
            f.write(f"background assets/new/bg_{name}.png\nambient {t['ambient']}\nfog {t['fog']}\nsoil {t['soil']}\nweather {t['weather']}\n")
            f.write(''.join(f'waypoint {a} {b}\n' for a, b in t['wp']))
            f.write(''.join(f'airpoint {a} {b}\n' for a, b in t.get('air', ())))
            f.write(''.join(f'zone {k} {x * 2} {y * 2} {w * 2} {h * 2}\n' for k, x, y, w, h in s.zones))
            f.write(''.join(f'top assets/new/{n}.png {int(x * 2)} {int(y * 2)} {int(b * 2)}\n' for n, x, y, b in s.tops))
            f.write(''.join(f'light {int(x * 2)} {int(y * 2)} {int(r * 2)} {c}\n' for x, y, r, c in s.lights) + f'[/{mid}]\n')
        L = sum(abs(a[0] - b[0]) + abs(a[1] - b[1]) for a, b in zip(t['wp'], t['wp'][1:])) * 60
        print(mid, 'o xay duoc', sum(v == 0 for q in grid for v in q), 'den', len(s.lights), 'px duong', L)

    def top(s, name, im, cx, by):
        """lop phu ve theo chieu sau cung quai: khong nam trong nen, nhung van che o"""
        im.save(f'{OUT}/{name}.png')
        x0, y0 = int(cx - im.width / 2), int(by - im.getbbox()[3])
        s.tops.append((name, x0, y0, by))
        s.mark[y0 : y0 + im.height, x0 : x0 + im.width] |= np.asarray(im)[..., 3] > 0


def outpost():
    t = dict(
        seed=71,
        wp=[(5.5, -1.5), (5.5, 6.5), (12.5, 6.5), (12.5, 13.5), (6.5, 13.5), (6.5, 22.5), (12.5, 22.5), (12.5, 28.5), (5.5, 28.5), (5.5, 32.5)],
        ambient='e4c6ae', fog='ffd9a0 20', soil='c49a62', weather='dust', shadow=(0.75, 0.3, 0.66),
    )
    s = Field(t)
    s.ground(['a87c4c', 'b98c58', 'c89c66', 'd6ac76', 'e4c08c'], 71)
    yy, xx = np.mgrid[0:H, 0:W]
    rip = np.sin((yy + noise(W, H, 40, 3) * 60 + xx * 0.18) * 0.62)  # gon cat
    dune = noise(W, H, 60, 9) > 0.55
    s.c.a[(rip > 0.88) & dune, :3] = rgb('e6c692')
    s.c.a[(rip < -0.94) & dune, :3] = rgb('b98c58')
    for cx, cy, rx, ry in ((560, 330, 74, 40), (105, 280, 58, 40)):  # nen dam cua can cu
        q = np.hypot((xx - cx) / rx, (yy - cy) / ry) + (noise(W, H, 9, 44) - 0.5) * 0.4
        s.c.a[(q < 1) & (noise(W, H, 4, 45) > 0.35), :3] = rgb('b08a5c')
    s.asphalt(['4a4650', '5a5560', '6a6570', '7a7480'], ['7a5c40', 'e8c890'], 'e2b050', 5.0)
    drift = (s.e < 30) & (s.e > 15) & (noise(W, H, 14, 55) > 0.62)  # cat phu mep duong
    s.c.a[drift & ((xx + yy) % 2 == 0), :3] = rgb('c89c66')
    s.c.a[drift & (s.e > 22), :3] = rgb('bd9160')
    for k in range(2):  # vet banh xe
        for off in (-9, 8):
            m = (abs(s.d - 12 - off * 0.4) < 1.2) & (noise(W, H, 6, 60 + k) > 0.62)
            s.c.a[m & (s.d < 26), :3] = rgb('3c3944')
    for x, y, r in ((285, 268, 17), (770, 262, 15), (355, 462, 13), (620, 470, 12), (150, 335, 12)):  # ho dan cu
        q = np.hypot((xx - x) / r, (yy - y) / (r * 0.56)) + (noise(W, H, 4, x) - 0.5) * 0.3
        s.c.a[(q < 1.35) & (q >= 1) & (noise(W, H, 3, 5) > 0.35), :3] = rgb('8f6a42')
        s.c.a[q < 1, :3] = rgb('7a5838')
        s.c.a[(q < 0.75), :3] = rgb('54402f')
        s.c.a[(q < 1) & (yy > y + r * 0.2) & (q > 0.75), :3] = rgb('e0bc88')
    for _ in range(420):
        x, y = s.r.randrange(W - 6), s.r.randrange(4, H)
        if s.d[y, x] < 36:
            continue
        q = s.r.random()
        if q < 0.45:
            s.c.px([(x, y), (x + 1, y)], s.r.choice(['8f6a42', 'f2d8aa']))
        elif q < 0.75:  # co kho
            k = s.r.choice(['8a7a48', 'a8935a', '6f6440'])
            s.c.px([(x, y), (x, y - 1), (x + 1, y - 2), (x + 2, y), (x + 2, y - 1), (x + 4, y), (x + 5, y - 1)], k)
        else:
            s.c.px([(x, y), (x + 1, y), (x + 1, y + 1)], '8a7058')
            s.c.px([(x, y - 1), (x + 1, y - 1)], 'c8b090')

    # moc: cong be tong dia ngoai, thap chuong o loi ra
    s.lay(gate(['4d4640', '6e6458', '948876', 'bcae98'], ['4a2f3a', '7a3f4a']), 12, 224, 0, [(35, 66, 90, 'ff5a6a')])
    bx, by = 908, 143
    s.lay(belltower(), bx, by, 0.7, [(52, 80, 150, 'ffc870'), (8, 50, 60, 'ffd890'), (96, 50, 60, 'ffd890')])
    s.lay(bagwall(7, 2), 906, 149, 0)
    # ham be tong: duong chay ngang y = 210, x 468..644
    s.top('top_tunnel', tunnel(), 556, 252)
    s.zones.append(('tunnel', 482, 176, 148, 68))
    s.lights += [(472, 200, 46, 'ff7a5a'), (640, 200, 46, 'ff7a5a')]
    dark = (abs(xx - 556) < 92) & (s.d < 30)
    s.c.a[dark, :3] = (s.c.a[dark, :3] * 0.45).astype(np.uint8)
    # can cu giua: tuong ro da, leu, ra da
    s.lay(hesco(4, seed=1), 270, 236)
    s.lay(tent(), 296, 330, lamps=[(23, 45, 40, 'ffc870'), (80, 45, 40, 'ffc870')])
    s.lay(watchtower(), 338, 176, lamps=[(37, 27, 130, 'ffe0a0')])
    s.lay(radar(), 786, 330)
    s.lay(hesco(3, seed=3), 792, 214)
    s.lay(tent(OD, 86), 596, 340, lamps=[(21, 45, 40, 'ffc870'), (72, 45, 40, 'ffc870')])
    s.lay(hesco(3, seed=2), 80, 122)
    s.lay(wreck(), 90, 352, lamps=[(20, 28, 60, 'ff8a40')])
    s.lay(hesco(2, False, 4), 118, 442)
    s.lay(tent(SD, 80), 760, 118)
    s.lay(hesco(4, seed=5), 520, 118)
    s.lay(bagwall(5), 496, 300)
    s.lay(bagwall(4), 660, 482)
    s.lay(hesco(3, True, 6), 726, 508)
    s.lay(hesco(5, True, 7), 262, 524)
    s.lay(watchtower(), 936, 330, lamps=[(37, 27, 130, 'ffe0a0')])
    FL = [(20, 26, 105, 'ffd9a0')]
    for x, y in ((176, 146), (446, 470), (822, 176), (180, 352)):
        s.lay(flood(), x, y, 0.5, FL)
    s.fill([crates(0), drums(2), rock(3, ['6b5236', '8f7450', 'b89a70', 'dcc49a'], None, 0.9), barrier(1), crates(1), tires(), rock(8, ['6b5236', '8f7450', 'b89a70', 'dcc49a'], None, 1.0), drums(0)], 0.2)
    s.write('outpost', 'MAP_7', 'map7')


def fill(s, pool, p):
    cand = [(i, j) for i in range(2, 18) for j in range(32)]
    s.r.shuffle(cand)
    k = 0
    for i, j in cand:
        if s.free(i, j) and s.r.random() < p and not (s.mark | s.paint)[i * T : i * T + T, j * T : j * T + T].any():
            s.lay(pool[k % len(pool)], j * T + 15 + s.r.randint(-1, 1), i * T + 28)
            k += 1


Field.fill = fill


def port():
    t = dict(
        seed=83,
        wp=[(12.5, -1.5), (12.5, 5.5), (9.5, 5.5), (9.5, 10.5), (13.5, 10.5), (13.5, 15.5), (4.5, 15.5), (4.5, 22.5), (12.5, 22.5), (12.5, 27.5), (7.5, 27.5), (7.5, 32.5)],
        air=[(7.5, -1.5), (7.5, 32.5)],
        ambient='5a6aa8', fog='88a8e0 26', soil='5f6c7e', weather='rain', shadow=(0.6, 0.3, 0.6),
    )
    s = Field(t)
    yy, xx = np.mgrid[0:H, 0:W]
    s.c.a[..., :3] = setts(['49566c', '566378', '606e82', '69788c', '7888a0'], 5, 45, 30)  # san be tong tam lon
    n = noise(W, H, 34, 6)
    m = n < 0.3
    s.c.a[m, :3] = (s.c.a[m, :3] * 0.88).astype(np.uint8)
    s.asphalt(['262c40', '2e354a', '373f56', '434c64'], ['39445a', '8494ac'], 'd8dee8', 1.0, 'd8a83c')
    # mat nuoc goc trai tren + ke be tong
    q = np.maximum(xx - 148, (yy - 262))
    w = (q < 0) & (s.d > 34)
    water(s, w, ['14304e', '1b4468', '26608a', '66b0cc'], 9)
    ripples(s, w, 12, '3f86a8')
    kerb = (q >= 0) & (q < 9) & (s.d > 34)
    s.c.a[kerb, :3] = rgb('8b98ac')
    s.c.a[(q >= 0) & (q < 2) & (s.d > 34), :3] = rgb('c6d0de')
    s.c.a[(q >= 7) & (q < 9), :3] = rgb('39445a')
    haz = (q >= 2) & (q < 7) & ((xx + yy) // 7 % 2 == 0)
    s.c.a[haz, :3] = rgb('dcae4a')
    s.paint |= w | kerb
    for x, y, L, c0 in ((250, 392, 3, 'f0f4f8'), (384, 226, 4, 'f0f4f8'), (590, 270, 3, 'f0f4f8'), (745, 250, 3, 'f0f4f8')):  # o do son trang
        for k in range(L + 1):
            for b in range(2):
                X = x + k * 24 + b
                for Y in range(y, y + 40):
                    if s.d[Y, X] > 34 and s.r.random() > 0.25:
                        s.c.a[Y, X, :3] = rgb('a8b6c8')
    for cx, cy, rx, ry in ((400, 340, 34, 11), (590, 430, 40, 12), (250, 372, 26, 8), (770, 330, 22, 8), (610, 165, 26, 7), (130, 395, 26, 7)):  # vung nuoc mua: anh den
        z = np.hypot((xx - cx) / rx, (yy - cy) / ry) + (noise(W, H, 7, cx) - 0.5) * 0.6
        s.c.a[z < 1, :3] = rgb('3c5a7c')
        s.c.a[(z < 0.82) & (noise(W, H, 6, cy) > 0.5), :3] = rgb('5a82a8')
        s.c.a[(z < 0.7) & (yy % 4 == 0) & (noise(W, H, 5, cy) > 0.62), :3] = rgb('f0c070')

    s.lay(gate(['303843', '4c5a72', '6c81a1', '94a3bb'], ['2c2f5a', '4a3f7a']), 12, 434, 0, [(35, 66, 90, 'ff5a6a')])
    s.lay(belltower(), 908, 203, 0.7, [(52, 80, 150, 'ffc870'), (8, 50, 60, 'ffd890'), (96, 50, 60, 'ffd890')])
    # can truc: mot cai dung tren ke, mot cai bac qua duong (lop phu)
    s.lay(crane(CTN['sea'], 96, 138, 0.72), 128, 338, 0.5, [(20, 14, 50, 'ff6a5a'), (121, 14, 50, 'ff6a5a'), (72, 50, 70, 'c8ecff')])
    s.top('top_crane', crane(CTN['rust'], 92, 118, 0.3), 480, 384)
    s.lights += [(434, 276, 50, 'ff6a5a'), (526, 276, 50, 'ff6a5a'), (480, 300, 90, 'ffd890')]
    # day thung hang
    A = [
        (['sea', 'rust', 'must'], 262, 268), (['moss', 'pale'], 356, 262), (['rust', 'sea'], 254, 172), (['must', 'moss', 'plum'], 356, 170),
        (['pale', 'rust'], 590, 262), (['sea', 'must'], 590, 354), (['moss', 'rust', 'pale'], 764, 172), (['plum', 'sea'], 770, 268),
        (['must'], 246, 486), (['must', 'pale'], 912, 368), (['sea', 'moss'], 916, 448), (['rust', 'plum'], 718, 500),
    ]
    for k, (rows, x, y) in enumerate(A):
        s.lay(stack(rows, seed=k), x, y)
    for k, (rows, x, y) in enumerate(((['must'], 418, 172), (['pale', 'sea'], 640, 452), (['rust'], 540, 470), (['moss', 'must'], 398, 330), (['plum'], 74, 500))):
        s.lay(stack(rows, 32, 26, 42, 20 + k, True), x, y)
    for x, y in ((160, 60), (162, 120), (162, 180), (30, 276)):
        s.lay(bollard(), x, y)
    FL = [(20, 26, 130, 'ffc078')]
    for x, y in ((196, 238), (306, 384), (520, 236), (655, 252), (756, 380), (846, 158), (575, 508), (420, 254), (850, 482)):
        s.lay(flood(), x, y, 0.5, FL)
    s.fill([pallets(), drums(1), spool(), barrier(1, True), crates(1), tires(), drums(3), barrier(1)], 0.15)
    s.write('port', 'MAP_8', 'map8')


def show(name, path):
    """to xem truoc: nen + lop phu + luoi o xay duoc, chua co anh sang"""
    f = {'outpost': 'map7', 'port': 'map8'}[name]
    im = Image.open(f'{OUT}/bg_{name}.png').convert('RGBA')
    L = open(f'{ROOT}/Tower/data/{f}.txt').read().split('\n')
    for l in L:
        if l.startswith('top '):
            _, p, x, y, b = l.split()
            im.alpha_composite(Image.open(f'{ROOT}/Tower/{p}'), (int(x) // 2, int(y) // 2))
    k = L.index('layout')
    g = Image.new('RGBA', im.size)
    for i in range(18):
        for j, v in enumerate(L[k + 1 + i].split()):
            if v == '0':
                g.paste((120, 255, 140, 60), (j * T + 3, i * T + 3, j * T + T - 3, i * T + T - 3))
    im.alpha_composite(g)
    im.resize((1920, 1080), 0).save(path)


if __name__ == '__main__':
    outpost()
    port()
    if len(sys.argv) > 1:
        show('outpost', sys.argv[1] + '7.png')
        show('port', sys.argv[1] + '8.png')
