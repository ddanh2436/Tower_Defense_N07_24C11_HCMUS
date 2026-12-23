"""Ve quai moi vao Tower/assets/new: moi con 3 huong (D/U/S, S quay TRAI) x Walk+Death x 6 khung.

Chay: python tools/make_enemies.py [xem.png]"""

import math
import random
import sys

from pix import *


def ph(f, i=0):
    return 2 * math.pi * f / 6 + i * math.pi


def bob(f):
    return [0, -1, -1, 0, -1, -1][f]


def legs_side(c, f, x, y, ramp, foot, sp=3.6, r=2.0, sepx=1.5, lift=2.2):
    for i in (1, 0):
        a = ph(f, i)
        fx = x + math.cos(a) * sp + (i * 2 - 1) * -sepx * 0.4
        fy = y - max(0, math.sin(a)) * lift
        c.cap(x + (0.5 - i) * sepx, y - 6, fx, fy - 1, r + 0.4, r, ramp, sep=True, amb=-0.25 * i)
        c.cap(fx - 1.4, fy, fx + 0.8, fy, 1.5, 1.4, foot, sep=True, amb=-0.2 * i)


def legs_front(c, f, x, y, ramp, foot, gap=4.0, r=2.1, lift=2.6):
    for i in (0, 1):
        a = ph(f, i)
        s = i * 2 - 1
        up = max(0, math.sin(a)) * lift
        dn = max(0, -math.sin(a)) * 1.0
        c.cap(x + s * gap * 0.8, y - 6, x + s * gap, y - 1 - up + dn, r + 0.3, r, ramp)
        c.cap(x + s * gap - 0.6, y - up + dn, x + s * gap + 0.6, y - up + dn, 1.6, 1.6, foot)


# ---------------------------------------------------------------- 1. LINH KHIEN: lung tran, khien go
def shield_face(c, x, y, rx, ry):
    c.ell(x, y, rx, ry, 'steel', sep=K)
    c.ell(x, y, rx - 1.6, ry - 1.6, 'wood', sep='3d3333')
    for dx in (-4, 0, 4):
        if abs(dx) < rx - 2:
            c.line(x + dx, y - ry + 3, x + dx, y + ry - 3, '734c44', only=True)
    c.line(x - rx + 3, y + 1, x + rx - 3, y + 1, '6c81a1', only=True)
    c.line(x - rx + 3, y + 2, x + rx - 3, y + 2, '405273', only=True)
    c.ell(x, y + 1, 2.7, 2.7, 'steel', sep=K)
    c.px([(x - 1, y)], 'f1f6f0')


def helm(c, x, y, d):
    c.ell(x, y, 6.4, 6.2, 'dsteel', sep=K, clip=lambda X, Y: Y < y + 1.2)
    c.line(x - 6, y + 1, x + 6, y + 1, 'de9f47')
    c.line(x - 5, y + 2, x + 5, y + 2, '303843', only=True)
    c.cap(x, y - 6, x + (2 if d == 'S' else 0), y - 9, 1.4, 1.9, 'red', sep=K)


def shield(f, d):
    c = C(48)
    b = bob(f)
    sw = math.sin(ph(f)) * 0.8
    if d == 'S':
        c.cap(33, 26 + b, 35.5, 23 + b, 0.9, 0.9, 'pink')
        c.px([(36, 24 + b), (35, 25 + b)], 'eb9661')
        legs_side(c, f, 26, 38, 'pink', 'leather')
        c.ell(26.5, 28 + b, 7.2, 7.6, 'pink', ang=-12, sep=K)
        c.line(23, 21 + b, 31, 33 + b, '734c44', only=True)
        c.line(24, 21 + b, 32, 32 + b, '3d3333', only=True)
        c.poly([(20.5, 31 + b), (33, 31 + b), (32, 36 + b), (27, 37 + b), (21, 36 + b)], 'leather', 2, sep='3d3333')
        c.ell(20, 20.5 + b, 5.6, 5.4, 'pink', sep='b55945')
        c.ell(14.6, 22.3 + b, 2.5, 2.2, 'pink', sep='b55945')
        c.px([(13, 22 + b), (13, 23 + b)], 'b55945')
        helm(c, 20.5, 19 + b, d)
        c.px([(17, 21 + b), (17, 20 + b)], K)
        c.px([(18, 21 + b)], 'f1f6f0')
        c.cap(24, 21 + b, 26, 18.5 + b, 1.7, 0.6, 'pink', sep='b55945')
        c.cap(24, 27 + b, 15, 29 + b + sw, 2.0, 1.8, 'pink', sep='b55945')
        x = 11.5 + sw * 0.6  # khien nhin nghieng
        c.poly(
            [
                (x + 2.6, 18 + b),
                (x - 0.5, 20 + b),
                (x - 2.6, 24 + b),
                (x - 3, 28 + b),
                (x - 2.2, 33 + b),
                (x, 36.5 + b),
                (x + 2.6, 38 + b),
            ],
            'wood',
            2.5,
            sep=K,
        )
        c.line(x + 2, 18 + b, x + 2, 38 + b, '6c81a1', only=True)
        c.line(x + 3, 19 + b, x + 3, 37 + b, '405273', only=True)
        c.ell(x - 3.2, 28 + b, 1.8, 2.4, 'steel', sep=K)
    elif d == 'D':
        legs_front(c, f, 24, 38, 'pink', 'leather')
        c.ell(24, 28 + b, 8, 8, 'pink', sep=K)
        for s in (-1, 1):
            c.cap(24 + s * 4.5, 18 + b, 24 + s * 8.2, 16 + b, 2.0, 0.7, 'pink', sep='b55945')
        c.ell(24, 20.5 + b, 6.0, 5.5, 'pink', sep='b55945')
        helm(c, 24, 18.5 + b, d)
        c.px([(21, 21 + b), (27, 21 + b)], K)
        c.px([(20, 21 + b), (26, 21 + b)], 'f1f6f0')
        c.ell(24, 23 + b, 2.8, 1.9, 'pink', sep='b55945')
        c.px([(23, 23 + b), (25, 23 + b)], 'b55945')
        shield_face(c, 24 + sw * 0.7, 30.5 + b * 0.5, 9.2, 8.2)
    else:
        shield_c = 24 + sw * 0.7
        c.ell(shield_c, 29 + b, 10.4, 8.8, 'dsteel', sep=None)
        legs_front(c, f, 24, 38, 'pink', 'leather')
        c.ell(24, 27.5 + b, 8, 8.2, 'pink', sep=K)
        c.line(18, 22 + b, 29, 33 + b, '734c44', only=True)
        c.line(19, 22 + b, 30, 33 + b, '3d3333', only=True)
        c.line(30, 22 + b, 19, 33 + b, '734c44', only=True)
        c.line(29, 22 + b, 18, 33 + b, 'a57855', only=True)
        c.poly([(17.5, 32 + b), (30.5, 32 + b), (30, 37 + b), (24, 38 + b), (18, 37 + b)], 'leather', 2, sep='3d3333')
        c.px([(24, 31 + b), (25, 30 + b), (25, 29 + b), (24, 29 + b), (23, 30 + b), (22, 29 + b)], 'b55945')
        for s in (-1, 1):
            c.cap(24 + s * 4.5, 18 + b, 24 + s * 8.2, 16 + b, 2.0, 0.7, 'pink', sep='b55945')
        c.ell(24, 20 + b, 5.8, 5.0, 'pink', sep='b55945')
        helm(c, 24, 19.5 + b, d)
        c.line(24, 14 + b, 24, 19 + b, '6c81a1', only=True)
    return c.outline()


# ---------------------------------------------------------------- 2. OC THACH: vo da xoan, than cam
def spiral(c, x, y, r, col='636663'):
    for i in range(64):
        t = i / 63 * 3.7 * math.pi
        q = r * (1 - i / 70)
        c.px([(x + math.cos(t + 2.6) * q, y + math.sin(t + 2.6) * q * 0.95)], col)


def snail(f, d):
    c = C(48)
    s = math.sin(ph(f))
    st = [0, 1, 2, 2, 1, 0][f]  # co-duoi
    if d == 'S':
        L = 9 - st
        c.poly(
            [(L, 36), (L + 3, 33), (30, 32), (38 - st * 0.6, 36), (41 - st, 39.4), (L + 1, 39.4)], 'orange', 3, sep=None
        )
        for i in range(5):
            c.px([(L + 6 + i * 6 + (f % 3) * 2, 39)], 'b55945')
        c.cap(L + 6, 35, L + 3, 27 + st * 0.5, 4.0, 3.2, 'orange', sep=None)
        for k, (dx, dy) in enumerate(((0, -5), (4, -6))):
            tx = L + 2 + dx + s * 0.8
            ty = 25 + dy + st * 0.5
            c.cap(L + 3 + dx * 0.7, 26, tx, ty, 1.0, 0.8, 'orange', sep='b55945')
            c.ell(tx, ty - 1, 1.6, 1.6, 'steel', sep='b55945', amb=0.3)
            c.px([(tx - 1, ty - 1)], K)
        c.px([(L, 30), (L + 1, 31), (L + 2, 31)], 'b55945')
        y = 24.5 + (1 if f in (2, 3) else 0)
        c.ell(26, y, 11.6, 11.0, 'stone', sep=K)
        spiral(c, 26, y + 0.5, 9)
        c.cap(33, y - 10, 35, y - 13, 2.4, 0.7, 'stone', sep='636663')
        c.cap(22, y - 11, 21, y - 14, 2.0, 0.6, 'stone', sep='636663')
        for p in ((18, y - 5), (19, y - 6), (20, y - 6), (31, y + 7), (32, y + 6)):
            c.px([p], '819447')
        c.px([(21, y - 7), (22, y - 7), (21, y - 6)], 'f1f6f0')
    elif d == 'D':
        y = 22 + (1 if f in (2, 3) else 0)
        c.ell(24, y, 11.0, 10.6, 'dstone', sep=None)
        c.cap(17, y - 9, 15, y - 12.5, 2.2, 0.7, 'stone', sep='636663')
        c.cap(31, y - 9, 33, y - 12.5, 2.2, 0.7, 'stone', sep='636663')
        c.cap(24, y - 10, 24, y - 13.5, 2.2, 0.7, 'stone', sep='636663')
        for t in range(200, 341, 5):
            c.px([(24 + math.cos(math.radians(t)) * 8, y + math.sin(math.radians(t)) * 7.6)], '636663')
        c.px([(17, y - 5), (18, y - 6), (19, y - 6)], '819447')
        w = 8.5 + st * 0.7
        c.poly(
            [(24 - w, 39.4), (24 - w + 1.5, 34), (19, 31), (29, 31), (24 + w - 1.5, 34), (24 + w, 39.4)],
            'orange',
            3,
            sep=K,
        )
        c.ell(24, 30.5 + st * 0.4, 5.4, 5.6, 'orange', sep='b55945')
        for k in (-1, 1):
            tx = 24 + k * 5 + s * 0.7 * k
            ty = 20.5 + st * 0.5 + k * s * 0.6
            c.cap(24 + k * 2.6, 27, tx, ty, 1.1, 0.9, 'orange', sep=K)
            c.ell(tx, ty - 1.5, 2.1, 2.1, 'steel', sep=K, amb=0.35)
            c.px([(tx, ty - 1)], K)
        c.px([(22, 33), (23, 34), (24, 34), (25, 34), (26, 33)], 'b55945')
        c.px([(20, 32), (28, 32)], 'eb9661')
    else:
        w = 9 + st * 0.7
        c.poly([(24 - w, 38), (24 - w + 2, 33), (24 + w - 2, 33), (24 + w, 38), (24, 41)], 'orange', 3, sep=None)
        for k in (-1, 1):
            c.cap(24 + k * 4, 16, 24 + k * 6 + s * 0.6, 11 + st * 0.4, 1.2, 0.9, 'orange', sep=None)
            c.ell(24 + k * 6 + s * 0.6, 10 + st * 0.4, 1.8, 1.8, 'steel', sep=None)
        y = 25 + (1 if f in (2, 3) else 0)
        c.ell(24, y, 12.0, 11.4, 'stone', sep=K)
        spiral(c, 24, y + 0.5, 9.6)
        c.cap(15, y - 7, 11.5, y - 10, 2.4, 0.7, 'stone', sep='636663')
        c.cap(33, y - 7, 36.5, y - 10, 2.4, 0.7, 'stone', sep='636663')
        c.cap(24, y - 10, 24, y - 14, 2.4, 0.7, 'stone', sep='636663')
        for p in ((16, y + 5), (17, y + 6), (18, y + 6), (18, y + 7), (31, y - 6), (32, y - 5)):
            c.px([p], '819447')
        c.px([(19, y - 7), (20, y - 8), (20, y - 7)], 'f1f6f0')
    return c.outline()


# ---------------------------------------------------------------- 3. DOI NEN: canh mang, nen chay tren dau
def flame(c, x, y, f):
    h = [4, 5, 4, 5, 3, 4][f]
    sx = [0, 0.6, 0, -0.6, 0, 0.6][f]
    c.flat([(x - 2, y), (x - 1.4, y - 2), (x + sx, y - h - 1), (x + 1.8, y - 2), (x + 2, y), (x, y + 1)], 'eb9661')
    c.flat([(x - 1, y), (x + sx * 0.6, y - h + 1.4), (x + 1, y)], 'fee1b8')
    c.px([(x, y)], 'f1f6f0')


MEM = ['593e47', '734c44', 'b55945', 'eb9661']


def bwing(c, sx, sy, k, up, w=16, back=False):
    """k=-1 trai/1 phai; up -1..1. Mang canh 3 noc xuong"""
    tipx, tipy = sx + k * w * (1 - 0.18 * abs(up)), sy - up * 10
    mx, my = sx + k * w * 0.45, sy - 6 - up * 4
    low = sy + 6 - up * 5
    m = [
        (sx, sy - 2),
        (mx, my),
        (tipx, tipy),
        (sx + k * w * 0.82, low - 1 - up * 2),
        (sx + k * w * 0.68, low - 3.5 - up * 1.6),
        (sx + k * w * 0.5, low + 1),
        (sx + k * w * 0.33, low - 1.5),
        (sx + k * 2, low + 1.5),
    ]
    c.poly(m, MEM, 2.5, sep=K, th=[0.2, 0.5, 0.97])
    for q in ((sx + k * w * 0.82, low - 1 - up * 2), (sx + k * w * 0.5, low + 1)):
        c.line(mx, my, *q, '303843', only=True)
    c.line(sx, sy - 2, mx, my, 'a57855')
    c.line(mx, my, tipx, tipy, 'a57855')
    c.px([(mx, my - 1), (mx + k, my - 1)], 'f2b888')


def bat(f, d):
    c = C(48)
    up = [1, 0.45, -0.35, -0.9, -0.45, 0.5][f]
    b = [1, 0, -1, -2, -1, 0][f]
    y = 26 + b
    if d == 'S':

        def side_wing(ox, amb, ln):  # canh nhin ngang: goc vai, khuyu cao, 3 noc xoe ra sau
            sh = (25 + ox, y - 1)
            el = (28 + ox, y - 3 - up * 8)
            tip = (32 + ox + 3 * (1 - abs(up)), y - 2 - up * 17 * ln)
            t2 = (39 + ox, y - 1 - up * 11 * ln)
            t3 = (38 + ox, y + 3 - up * 4 * ln)
            mid = lambda p, q, k=0.45: (
                (p[0] + q[0]) / 2 - (p[0] - sh[0]) * 0.12,
                (p[1] + q[1]) / 2 + (sh[1] - p[1]) * 0.22,
            )
            c.poly(
                [sh, el, tip, mid(tip, t2), t2, mid(t2, t3), t3, (31 + ox, y + 2 - up * 2), (27 + ox, y + 3)],
                MEM,
                2.5,
                sep=K,
                th=[0.2, 0.5, 0.97],
                amb=amb,
            )
            for q in (t2, t3):
                c.line(*el, *q, '593e47', only=True)
            c.line(*sh, *el, 'a57855')
            c.line(*el, *tip, 'a57855')
            c.px([(el[0], el[1] - 1)], 'f2b888')

        side_wing(-3, -0.35, 0.8)
        c.cap(29, y + 4, 34, y + 7, 1.6, 0.6, 'bat', sep=K)
        c.ell(24, y + 2, 6.8, 5.0, 'bat', ang=18, sep=K)
        c.ell(17.5, y - 1, 5.2, 4.8, 'bat', sep=K)
        c.poly([(18.5, y - 5), (24, y - 9.5), (22.4, y - 2.6)], 'bat', 2, sep=K)
        c.px([(21, y - 6), (22, y - 7), (21, y - 5)], 'b55945')
        c.ell(12.8, y + 0.4, 2.0, 1.7, 'leather', sep='3d3333')
        c.px([(11, y)], K)
        c.px([(15, y - 2), (15, y - 1), (16, y - 2)], 'c5cf4d')
        c.px([(15, y - 1)], K)
        c.px([(13, y + 3), (16, y + 3)], 'f1f6f0')
        c.cap(22, y + 7, 21, y + 9.5, 0.9, 0.8, 'bat', sep=None)
        c.cap(26, y + 7, 25.5, y + 9.5, 0.9, 0.8, 'bat', sep=None)
        c.poly([(14.4, y - 9.5), (17.6, y - 9.5), (17.8, y - 5), (14.2, y - 5)], 'cream', 2, sep=K)
        c.px([(14, y - 5), (18, y - 6)], 'fee1b8')
        flame(c, 16, y - 11, f)
        side_wing(0, 0, 1.0)
    else:
        for k in (-1, 1):
            bwing(c, 24 + k * 4, y - 1, k, up, 17)
        for k in (-1, 1):
            c.cap(24 + k * 2, y + 6, 24 + k * 2.4, y + 9, 1.0, 0.9, 'bat', sep=None)
        c.ell(24, y + 2, 5.4, 6.0, 'bat', sep=K)
        for k in (-1, 1):
            c.cap(24 + k * 3.6, y - 6, 24 + k * 5.8, y - 11, 2.0, 0.7, 'bat', sep=K)
        c.ell(24, y - 3, 5.6, 4.8, 'bat', sep='303843')
        if d == 'D':
            c.ell(24, y + 3.4, 2.8, 3.0, 'leather', sep=None)
            for k in (-1, 1):
                c.px([(24 + k * 3 - 0.2, y - 3), (24 + k * 3 - 0.2, y - 4), (24 + k * 2 - 0.2, y - 3)], 'c5cf4d')
                c.px([(24 + k * 2 - 0.2, y - 3)], K)
            c.px([(23, y - 1), (24, y - 1), (25, y - 1)], '3d3333')
            c.px([(22, y + 1), (26, y + 1)], 'f1f6f0')
            c.line(22, y, 26, y, K)
        else:
            c.line(24, y - 1, 24, y + 6, '303843', only=True)
            c.px([(22, y - 4), (26, y - 4)], '7a5859')
        c.poly([(22, y - 11), (26, y - 11), (26.3, y - 6), (21.7, y - 6)], 'cream', 2, sep=K)
        c.px([(21, y - 6), (22, y - 5), (27, y - 7), (26, y - 5)], 'fee1b8')
        flame(c, 24, y - 12.5, f)
    return c.outline()


# ---------------------------------------------------------------- 4. THAY QUA: ao choang, mo dai, den xanh
def lantern(c, x, y, f):
    g = f % 3 != 1
    c.line(x, y - 5, x, y - 3, 'de9f47')
    c.poly(
        [(x - 2.4, y - 2.4), (x + 2.4, y - 2.4), (x + 2.8, y + 2.6), (x - 2.8, y + 2.6)],
        ['44702d', 'a6b04f', 'c5cf4d', 'f1f6f0'],
        2,
        sep=K,
        amb=0.25 if g else 0,
    )
    c.line(x - 2, y - 3, x + 2, y - 3, 'de9f47')
    c.line(x - 2, y + 3, x + 2, y + 3, 'b55945')
    c.px([(x, y), (x, y - 1)], 'f1f6f0')


def crow(f, d):
    c = C(48)
    b = bob(f)
    sw = math.sin(ph(f)) * 1.6
    hem = 38
    robe = ['0c0f2a', '303843', '405273', '6c81a1']
    if d == 'S':
        for i in (0, 1):
            a = ph(f, i)
            fx = 25 + math.cos(a) * 3.2
            fy = 39 - max(0, math.sin(a)) * 1.6
            c.line(fx, fy - 2, fx, fy, 'de9f47')
            c.px([(fx - 1, fy), (fx - 2, fy)], 'de9f47')
        c.poly(
            [
                (21, 20 + b),
                (28, 20 + b),
                (32 + sw * 0.3, 28 + b),
                (35 + sw, hem - 1),
                (32 + sw, hem - 2.5),
                (29 + sw * 0.6, hem),
                (25, hem - 2),
                (21 - sw * 0.4, hem),
                (18 - sw * 0.5, hem - 2),
                (19, 28 + b),
            ],
            robe,
            4,
            sep=None,
        )
        c.line(29, 24 + b, 31 + sw * 0.5, 35, '0c0f2a', only=True)
        c.line(24, 26 + b, 23, 36, '0c0f2a', only=True)
        for i in range(4):
            c.px([(28 + i * 1.6, 22 + b + i * 2), (29 + i * 1.5, 23 + b + i * 2)], '6c81a1')
        c.ell(22, 16 + b, 6.2, 5.8, robe, sep=K, th=[-0.1, 0.5, 0.88])
        c.poly(
            [(18.5, 14.5 + b), (15, 14.6 + b), (10, 17 + b), (6.5, 21.5 + b), (12, 20 + b), (18, 19.4 + b)],
            'gold',
            2.5,
            sep=K,
        )
        c.line(9, 20 + b, 17, 17.6 + b, 'b55945', only=True)
        c.ell(18.6, 14.8 + b, 1.9, 1.9, 'steel', sep=K, amb=0.2)
        c.px([(18, 15 + b)], 'df3532')
        c.poly([(15.5, 11.5 + b), (28.5, 10.5 + b), (28.5, 12.6 + b), (15.5, 13 + b)], 'leather', 1.5, sep=K)
        c.poly([(18.5, 11 + b), (20, 6 + b), (26, 5.5 + b), (27, 10.5 + b)], 'leather', 2.5, sep=None)
        c.line(19, 10 + b, 27, 9.5 + b, 'b22d2d')
        c.poly([(17, 22 + b), (22, 20 + b), (28, 21.5 + b), (26, 25 + b), (19, 25.5 + b)], 'red', 2, sep=K)
        c.cap(24, 26 + b, 14.5, 26 + b + sw * 0.4, 2.6, 1.7, robe, sep=K)
        c.px([(13, 26 + b + sw * 0.4)], 'de9f47')
        c.line(12.5, 13 + b, 12.5, 39, '734c44')
        c.line(13.5, 14 + b, 13.5, 39, '3d3333')
        c.line(8, 23 + b, 13, 23 + b, '734c44')
        lantern(c, 8.4 + sw * 0.4, 29 + b, f)
    else:
        for i in (0, 1):
            up = max(0, math.sin(ph(f, i))) * 2
            x = 21 + i * 6
            c.line(x, 38 - up, x, 40 - up, 'de9f47')
            c.px([(x - 1, 40 - up), (x + 1, 40 - up)], 'de9f47')
        c.poly(
            [
                (20, 20 + b),
                (28, 20 + b),
                (32.5, 28 + b),
                (34 + sw * 0.6, hem - 1),
                (31, hem - 2.4),
                (28 + sw * 0.4, hem),
                (24, hem - 2),
                (20 + sw * 0.4, hem),
                (17, hem - 2.4),
                (14 + sw * 0.6, hem - 1),
                (15.5, 28 + b),
            ],
            robe,
            4,
            sep=None,
        )
        for k in (-1, 1):
            c.line(24 + k * 3, 26 + b, 24 + k * 4, 36, '0c0f2a', only=True)
        for k in (-1, 1):
            for i in range(4):
                c.px([(24 + k * (6 + i * 0.8), 23 + b + i * 2)], '6c81a1' if k < 0 else '405273')
        c.ell(24, 16 + b, 6.0, 5.8, robe, sep=K, th=[-0.1, 0.5, 0.88])
        if d == 'D':
            c.poly(
                [(17, 21 + b), (24, 23 + b), (31, 21 + b), (29, 25 + b), (24, 26 + b), (19, 25 + b)], 'red', 2, sep=K
            )
            for k in (-1, 1):
                c.ell(24 + k * 3.2, 14.8 + b, 1.9, 1.9, 'steel', sep=K, amb=0.2)
                c.px([(24 + k * 3, 15 + b)], 'df3532')
            c.poly([(22, 15.5 + b), (26, 15.5 + b), (25.4, 21 + b), (24, 26.5 + b), (22.6, 21 + b)], 'gold', 2, sep=K)
            c.line(24, 17 + b, 24, 24 + b, 'b55945', only=True)
        else:
            c.poly(
                [(17, 21 + b), (24, 22 + b), (31, 21 + b), (30, 25 + b), (24, 25.5 + b), (18, 25 + b)], 'red', 2, sep=K
            )
            c.poly([(26, 25 + b), (29, 25 + b), (30 + sw * 0.5, 32 + b), (27 + sw * 0.5, 32 + b)], 'red', 1.5, sep=K)
            c.line(24, 27 + b, 24, 36, '0c0f2a', only=True)
        c.poly([(16, 11.4 + b), (32, 11.4 + b), (32, 13 + b), (16, 13 + b)], 'leather', 1.5, sep=K)
        c.poly([(20, 11 + b), (20.6, 5.5 + b), (27.4, 5.5 + b), (28, 11 + b)], 'leather', 2.5, sep=None)
        c.line(20, 10 + b, 28, 10 + b, 'b22d2d')
        k = -1 if d == 'D' else 1
        hx = 24 + k * 10
        c.cap(24 + k * 5, 24 + b, hx, 26 + b, 2.6, 1.7, robe, sep=K)
        c.px([(hx + k, 26 + b)], 'de9f47')
        c.line(hx + k * 1.5, 13 + b, hx + k * 1.5, 39, '734c44')
        c.line(hx + k * 1.5 + 1, 14 + b, hx + k * 1.5 + 1, 39, '3d3333')
        c.line(hx + k * 1.5, 20 + b, hx + k * 5, 20 + b, '734c44')
        lantern(c, hx + k * 5 + sw * 0.3, 26 + b, f)
    return c.outline()


# ---------------------------------------------------------------- 5. NAM BIT TAI: mu keo sup, mien chuong
def mush(f, d):
    c = C(48)
    b = bob(f)
    q = [0, 0.6, 1, 0, 0.6, 1][f]
    stem = ['a57855', 'bcad9f', 'fee1b8', 'f1f6f0']
    if d == 'S':
        legs_side(c, f, 24.5, 38.4, stem, 'leather', sp=3.2, r=2.2)
    else:
        legs_front(c, f, 24, 38.4, stem, 'leather', gap=3.6, r=2.3)
    x = 24.5 if d == 'S' else 24
    c.ell(x, 30 + b, 6.4, 6.6, stem, sep='a57855')
    if d == 'S':
        c.px([(19, 29 + b), (19, 30 + b)], K)
        c.px([(20, 29 + b)], 'f1f6f0')
        c.px([(18, 33 + b), (19, 33 + b), (20, 32 + b)], '734c44')
        c.px([(21, 32 + b)], 'eb9661')
    elif d == 'D':
        for k in (-1, 1):
            c.px([(24 + k * 3, 29 + b), (24 + k * 3, 30 + b)], K)
            c.px([(24 + k * 4, 32 + b)], 'eb9661')
        c.px([(22, 33 + b), (23, 32 + b), (24, 32 + b), (25, 32 + b), (26, 33 + b)], '734c44')
    top = 11 + b + q
    low = 27 + b
    pts = [
        (x - 13.5, low),
        (x - 13, low - 6),
        (x - 9.5, top + 4),
        (x - 4, top),
        (x + 4, top),
        (x + 9.5, top + 4),
        (x + 13, low - 6),
        (x + 13.5, low),
        (x + 9, low + 2),
        (x + 4, low - 0.5),
        (x, low + 0.6),
        (x - 4, low - 0.5),
        (x - 9, low + 2),
    ]
    c.poly(pts, 'red', 7, sep=K, th=[0.2, 0.56, 0.97])
    spots = {
        'D': [(-6, 6, 2.6, 2.2), (3, 4, 3, 2.2), (8.5, 11, 2.0, 2.4), (-1, 11.5, 2, 1.6), (-10.5, 12, 1.4, 1.8)],
        'U': [(5, 6, 2.8, 2.2), (-4, 4.4, 2.6, 2), (-8.5, 11, 2, 2.4), (1, 11.5, 2.4, 1.8), (10.5, 12, 1.3, 1.8)],
        'S': [(-7.5, 7.5, 2.2, 2.2), (1, 4.6, 3, 2.1), (8, 9, 2.4, 2.4), (-2, 11.5, 2.2, 1.7)],
    }[d]
    for sx, sy, a, e in spots:
        c.ell(x + sx, top + sy, a, e, 'cream', sep='b22d2d', amb=0.15)
    c.line(x - 12, low, x - 9, low + 1, '593e47', only=True)
    c.line(x + 9, low + 1, x + 12, low, '593e47', only=True)
    hs = (-1, 1) if d != 'S' else (-0.35,)
    for k in hs:  # hai tay giu mep mu bit tai
        hx = x + k * (10.5 if d != 'S' else 14)
        c.cap(x + k * 5.5, 32.5 + b, hx, 27 + b + q * 0.5, 1.6, 1.8, stem, sep=K)
        c.ell(hx, 26 + b + q * 0.5, 2.3, 2.1, stem, sep=K)
    return c.outline()


# ---------------------------------------------------------------- 6. MOC NHAN 96x96: than go, nam vai, mat ho phach
def bark(c, x0, y0, x1, y1, n, seed):
    r = random.Random(seed)
    for _ in range(n):
        x, y = r.uniform(x0, x1), r.uniform(y0, y1)
        l = r.uniform(3, 8)
        c.line(x, y, x + r.uniform(-1, 1), y + l, '3d3333' if r.random() < 0.7 else 'a57855', only=True)


WD = ['3d3333', '593e47', '734c44', 'a57855', 'bcad9f']


def golem(f, d):
    c = C(96)
    s = math.sin(ph(f))
    co = math.cos(ph(f))
    b = [0, -1, -2, 0, -1, -2][f]
    Y = 0
    wt = [-0.05, 0.38, 0.74, 0.97]

    def fist(x, y, amb=0.0):
        c.ell(x, y, 8.4, 7.2, WD, sep=K, th=wt, amb=amb)
        bark(c, x - 6, y - 5, x + 5, y + 1, 6, int(x))
        for i in (-4, 0, 4):
            c.line(x + i, y + 3, x + i, y + 6, '3d3333', only=True)

    def leg(x, y, amb=0.0):
        c.cap(x, 62, x, y - 3, 7, 7.4, WD, sep=K, th=wt, amb=amb)
        bark(c, x - 5, 62, x + 4, y - 6, 7, int(x) * 3)
        for i in (-6, -1, 4):
            c.cap(x + i, y - 2, x + i - 1.4 + i * 0.2, y + 1.4, 2.4, 1.5, WD, sep='3d3333', th=wt, amb=amb)

    def shroom(x, y, r, st=4):
        c.cap(x, y, x, y + st, 1.6, 1.8, 'cream', sep=K)
        c.ell(x, y, r, r * 0.75, 'red', sep=K, clip=lambda X, YY: YY < y + 1.6)
        c.px([(x - r * 0.4, y - r * 0.3), (x + r * 0.3, y - r * 0.2)], 'fee1b8')

    def moss(pts):
        for x, y, r in pts:
            c.ell(x, y, r * 1.3, r * 0.75, 'moss', sep='303843')

    if d in 'DU':
        F = d == 'D'
        up0, up1 = max(0, s) * 5, max(0, -s) * 5
        for k, up in ((-1, up0), (1, up1)):
            leg(48 + k * 13, 84 - up + (1 if up == 0 else 0))
        # canh tay sau khi than
        c.poly(
            [
                (27, 28 + b),
                (36, 20 + b),
                (48, 18 + b),
                (60, 20 + b),
                (69, 28 + b),
                (68, 48 + b),
                (62, 66 + b),
                (48, 70 + b),
                (34, 66 + b),
                (28, 48 + b),
            ],
            WD,
            11,
            sep=K,
            th=wt,
        )
        bark(c, 32, 26 + b, 64, 58 + b, 46, 5 if F else 9)
        for k in (-1, 1):
            sw = s * k * 5
            ex, ey = 48 + k * 28, 48 + b + sw * 0.4
            hx, hy = 48 + k * 27, 68 + sw * 0.9
            c.cap(48 + k * 20, 32 + b, ex, ey, 7.2, 6, WD, sep=K, th=wt)
            c.cap(ex, ey, hx, hy, 5.6, 6.6, WD, sep=K, th=wt)
            bark(c, ex - 4, 38 + b, ex + 3, 56, 8, 11 + k)
            fist(hx, hy + 4)
            c.ell(48 + k * 19, 28 + b, 9, 7.6, WD, sep=K, th=wt)
            moss([(48 + k * 20, 22 + b, 6), (48 + k * 25, 26 + b, 4), (48 + k * 14, 21 + b, 4)])
        for x, y, x1, y1, r in (
            (41, 19, 35, 7, 3.2),
            (55, 19, 62, 5, 3.2),
            (36, 10, 29, 7, 1.8),
            (60, 10, 67, 9, 1.8),
            (61, 7, 60, 1, 1.6),
            (36, 8, 38, 2, 1.6),
        ):
            c.cap(x, y + b, x1, y1 + b, r, r * 0.5, WD, sep='3d3333', th=wt)
        for lx, ly in ((28, 7), (30, 4), (38, 1), (67, 8), (69, 11), (59, 1), (64, 3)):
            c.ell(lx, ly + b + 1, 2.6, 2.0, ['b55945', 'de9f47', 'eb9661', 'fee1b8'], ang=30, sep=K)
        if F:
            c.poly(
                [
                    (34, 28 + b),
                    (44, 25 + b),
                    (52, 25 + b),
                    (62, 28 + b),
                    (60, 42 + b),
                    (54, 46 + b),
                    (42, 46 + b),
                    (36, 42 + b),
                ],
                ['0c0f2a', '3d3333', '593e47', '734c44'],
                4,
                sep='3d3333',
                th=[0.3, 0.85, 1.2],
            )
            for k in (-1, 1):
                c.poly(
                    [(48 + k * 4, 34 + b), (48 + k * 12, 30 + b), (48 + k * 12, 35 + b), (48 + k * 6, 37 + b)],
                    ['b55945', 'de9f47', 'fee1b8', 'f1f6f0'],
                    2,
                    sep=None,
                    amb=0.35,
                )
                c.px([(48 + k * 8, 34 + b), (48 + k * 8, 35 + b)], 'df3532')
                c.cap(48 + k * 3, 32 + b, 48 + k * 13, 27 + b, 2, 2, WD, sep='3d3333', th=wt)
            c.poly(
                [
                    (40, 40 + b),
                    (43, 42 + b),
                    (46, 40 + b),
                    (49, 42 + b),
                    (52, 40 + b),
                    (56, 41 + b),
                    (54, 45 + b),
                    (42, 45 + b),
                ],
                ['b55945', 'de9f47', 'de9f47', 'fee1b8'],
                2,
                sep=None,
            )
            c.ell(48, 56 + b, 6.5, 6.0, ['734c44', 'a57855', 'bcad9f', 'fee1b8'], sep='3d3333')  # van go nguc
            for r in (4.4, 2.2):
                for t in range(0, 360, 14):
                    c.px(
                        [(48 + math.cos(math.radians(t)) * r, 56 + b + math.sin(math.radians(t)) * r * 0.95)], '734c44'
                    )
        else:
            shroom(41, 34 + b, 6)
            shroom(53, 42 + b, 7)
            shroom(45, 52 + b, 5)
            shroom(58, 30 + b, 4.4)
            moss([(38, 60 + b, 5), (56, 58 + b, 5), (48, 24 + b, 6)])
        if F:
            shroom(27, 17 + b, 5)
            shroom(71, 15 + b, 6.5)
            shroom(33, 20 + b, 3)
        else:
            shroom(70, 17 + b, 5)
            shroom(25, 15 + b, 6.5)
    else:
        for i in (1, 0):
            a = ph(f, i)
            leg(52 + math.cos(a) * 9 + i * 2, 84 - max(0, math.sin(a)) * 5, -0.22 * i)
        a = ph(f, 0)

        def arm(i, amb):
            sw = math.cos(ph(f, i)) * -9
            ex, ey = 47 + sw * 0.5 + i * 3, 50 + b
            hx, hy = 40 + sw + i * 3, 68 - max(0, math.sin(ph(f, i + 1))) * 3
            c.cap(50 + i * 2, 33 + b, ex, ey, 7, 6, WD, sep=K, th=wt, amb=amb)
            c.cap(ex, ey, hx, hy, 5.6, 6.4, WD, sep=K, th=wt, amb=amb)
            fist(hx - 1, hy + 4, amb)

        arm(1, -0.25)
        c.poly(
            [
                (33, 30 + b),
                (40, 21 + b),
                (54, 18 + b),
                (66, 24 + b),
                (71, 38 + b),
                (68, 56 + b),
                (60, 68 + b),
                (46, 68 + b),
                (38, 58 + b),
                (35, 44 + b),
            ],
            WD,
            11,
            sep=K,
            th=wt,
        )
        bark(c, 40, 26 + b, 66, 58 + b, 40, 21)
        shroom(67, 28 + b, 6.5)
        shroom(70, 42 + b, 5)
        shroom(64, 54 + b, 4)
        for x, y, x1, y1, r in ((50, 20, 54, 6, 3.4), (42, 22, 36, 10, 2.6), (53, 11, 61, 7, 1.8), (54, 7, 51, 1, 1.6)):
            c.cap(x, y + b, x1, y1 + b, r, r * 0.5, WD, sep='3d3333', th=wt)
        for lx, ly in ((61, 6), (63, 9), (50, 1), (35, 9), (33, 12), (56, 4)):
            c.ell(lx, ly + b + 1, 2.6, 2.0, ['b55945', 'de9f47', 'eb9661', 'fee1b8'], ang=30, sep=K)
        c.poly(
            [(28, 32 + b), (34, 27 + b), (44, 26 + b), (46, 42 + b), (40, 47 + b), (31, 45 + b), (27, 39 + b)],
            WD,
            5,
            sep=K,
            th=wt,
        )
        c.poly(
            [(27, 33 + b), (37, 30 + b), (39, 35 + b), (28, 37 + b)],
            ['0c0f2a', '0c0f2a', '3d3333', '3d3333'],
            2,
            sep=None,
        )
        c.poly(
            [(29, 33.5 + b), (36, 31.5 + b), (36, 34.5 + b), (30, 36 + b)],
            ['b55945', 'de9f47', 'fee1b8', 'f1f6f0'],
            2,
            sep=None,
            amb=0.35,
        )
        c.px([(31, 34 + b), (31, 35 + b)], 'df3532')
        c.cap(27, 31 + b, 39, 28 + b, 2, 2.2, WD, sep='3d3333', th=wt)
        c.poly(
            [(28, 41 + b), (31, 42.5 + b), (33, 41 + b), (36, 42.5 + b), (38, 41 + b), (37, 44 + b), (30, 44 + b)],
            ['b55945', 'de9f47', 'de9f47', 'fee1b8'],
            2,
            sep=None,
        )
        moss([(56, 22 + b, 7), (48, 22 + b, 5), (63, 26 + b, 4)])
        shroom(57, 16 + b, 5.5)
        arm(0, 0)
        c.ell(51, 30 + b, 9.4, 8, WD, sep=K, th=wt)
        bark(c, 45, 26 + b, 57, 32 + b, 6, 4)
        moss([(51, 24 + b, 6.5), (58, 27 + b, 4)])
    return c.outline()


# ---------------------------------------------------------------- 7. NHOT CHUA: nhot tim to gap ruoi, doi vuong mien
SLIME = ['4a2c5e', '754593', '9a62b8', 'd09be0']


def slimeking(f, d):
    c = C(48)
    # Nhun nhay: (ban kinh ngang, ban kinh doc, do cao khoi dat)
    rx, ry, up = [(11, 8, 0), (13, 7, 0), (10, 9, 2), (9, 10, 5), (10, 10, 4), (11, 9, 0)][f]
    x, y = 24, 37 - ry - up
    if d == 'S':  # nguoi ve truoc (trai) luc bat len
        x -= [0, 1, 2, 1, 0, 0][f]
    c.ell(x, y, rx - 0.2, ry - 0.2, SLIME, ang=-12 if d == 'S' and f in (2, 3) else 0, sep=K)
    if d != 'U':
        s = -3 if d == 'S' else 0
        for i in (-1, 1):
            c.px([(x + s + i * 4, y - 1), (x + s + i * 4, y), (x + s + i * 4, y + 1)], K)
        c.px([(x + s - 1, y + 3), (x + s, y + 3), (x + s + 1, y + 3)], '4a2c5e')
    top = y - ry - 4
    c.flat(
        [
            (x - 6, top - 3),
            (x - 3, top),
            (x, top - 5),
            (x + 3, top),
            (x + 6, top - 3),
            (x + 5, top + 5),
            (x - 5, top + 5),
        ],
        'de9f47',
        sep=K,
    )
    c.line(x - 4, top + 4, x + 4, top + 4, 'fee1b8', only=True)
    c.px([(x - 6, top - 3), (x, top - 5), (x + 6, top - 3)], 'fee1b8')
    c.px([(x, top + 2)], 'df3532')
    return c.outline()


# ---------------------------------------------------------------- CHET: giat nguoi -> nga -> vo thanh manh
# Manh vo cua tung con: (mau, ban kinh).
CH = {
    'shield': [('wood', 2.6), ('steel', 1.8), ('pink', 1.8), ('wood', 1.6), ('steel', 1.4)],
    'snail': [('stone', 3.2), ('stone', 2.4), ('dstone', 2.6), ('stone', 1.8), ('orange', 2)],
    'bat': [('cream', 2), ('bat', 1.8), ('bat', 1.4), ('robe', 1.4)],
    'crow': [('robe', 2.2), ('robe', 1.6), ('green', 2), ('gold', 1.4), ('robe', 1.6)],
    'slimeking': [(SLIME, 3), ('gold', 1.8), (SLIME, 2.4), ('gold', 1.4), (SLIME, 1.8)],
    'mush': [('red', 2.8), ('cream', 1.8), ('red', 2), ('cream', 1.4), ('cream', 1.6)],
    'golem': [('dwood', 6), ('wood', 5), ('moss', 4), ('dwood', 4.4), ('red', 4), ('wood', 3.6), ('dwood', 3)],
}


def death(name, base, d):
    w = base.size[0]
    k = w / 48
    out = []
    rnd = random.Random(name + d)
    ang = {'S': -1, 'D': 1, 'U': -1}[d]
    bits = [(r, s, rnd.uniform(-1, 1), rnd.uniform(-1.6, -0.5), rnd.uniform(-60, 60)) for r, s in CH[name] * 2]
    for f in range(6):
        if name == 'bat':
            body = tilt(base, ang * [-10, 25, 70, 110, 140, 150][f], dy=[-2, 2, 7, 11, 12, 12][f], pivot=(24, 26))
        elif name == 'golem':
            body = tilt(
                base,
                ang * [4, -5, -8, -10, -10, -10][f],
                dy=[0, 0, 2, 6, 10, 10][f],
                sy=[1, 0.96, 0.84, 0.62, 0.42, 0.3][f],
                sx=[1, 1.02, 1.08, 1.16, 1.2, 1.2][f],
                pivot=(48, 84),
            )
        elif name == 'slimeking':  # bep xuong tai cho
            body = tilt(
                base,
                0,
                sy=[1.1, 0.9, 0.7, 0.5, 0.35, 0.3][f],
                sx=[0.95, 1.05, 1.15, 1.25, 1.3, 1.3][f],
                pivot=(24, 37),
            )
        else:
            body = tilt(
                base,
                ang * [-8, 14, 38, 66, 80, 84][f],
                dy=[-1, 0, 0, -3, -5, -5][f],
                sy=[1.05, 0.96, 0.9, 0.9, 0.9, 0.9][f],
                pivot=(24, 39),
            )
        body = dissolve(body, [0, 0, 0.16, 0.42, 0.72, 1.1][f], seed=len(name))
        c = C(w)
        if f >= 2:
            t = f - 0.4
            for i, (r, s, vx, vy, a) in enumerate(bits):
                x = w / 2 + vx * k * (4 + 3.6 * t)
                y = min(w * 0.6 + vy * k * 5.2 * t + k * 1.25 * t * t, w * 0.82)
                q = s * (1 - 0.13 * f)
                if q > 0.7 and not (f == 5 and i % 2):
                    c.ell(x, y, q, q * 0.8, r, ang=a * t, sep=None)
        if f >= 3 and name in ('bat', 'crow', 'mush'):
            for i in range(4):
                c.ell(
                    24 + (i - 1.5) * 4 + rnd.uniform(-1, 1),
                    34 - f * 3 - i % 2 * 3,
                    1.8 - 0.2 * (f - 3),
                    1.6 - 0.2 * (f - 3),
                    (
                        ['87857c', 'bcad9f', 'd5d6db', 'f1f6f0']
                        if name != 'mush'
                        else ['b55945', 'eb9661', 'f2b888', 'fee1b8']
                    ),
                    sep=None,
                )
        c.outline()
        im = Image.new('RGBA', (w, w))
        sh = 0 if name in ('bat', 'golem', 'slimeking') else int(-ang * [0, 1, 5, 8, 9, 9][f])
        im.paste(body, (sh, 0), body)
        im.alpha_composite(c.img())
        out.append(im)
    return out


ALL = dict(shield=shield, snail=snail, bat=bat, crow=crow, mush=mush, golem=golem, slimeking=slimeking)


def main():
    for n, fn in ALL.items():
        for d in 'DUS':
            fr = [fn(f, d).img() for f in range(6)]
            strip(fr).save(f'{OUT}/{d}_{n}_Walk.png')
            strip(death(n, fr[0], d)).save(f'{OUT}/{d}_{n}_Death.png')


def sheet(path, z=3):
    A = os.path.join(OUT, '..')
    rows = [
        (n, d, k) for n in ALL if n != 'golem' for d, k in (('D', 'Walk'), ('U', 'Walk'), ('S', 'Walk'), ('S', 'Death'))
    ]
    W = 48 * z * 13
    o = Image.new('RGBA', (W, 48 * z * 13 + 96 * z * 2 + 10), (146, 160, 74, 255))

    def put(p, x, y):
        im = Image.open(p).convert('RGBA')
        o.alpha_composite(im.resize((im.width * z, im.height * z), 0), (x, y))

    put(f'{A}/D_Walk.png', 0, 0)
    put(f'{A}/S_Walk.png', 48 * z * 6 + 20, 0)
    for i, (n, d, k) in enumerate(rows):
        put(f'{OUT}/{d}_{n}_{k}.png', (i % 2) * (48 * z * 6 + 20), 48 * z * (1 + i // 2))
    y = 48 * z * 13
    put(f'{OUT}/D_golem_Walk.png', 0, y)
    put(f'{OUT}/S_golem_Walk.png', 0, y + 96 * z)
    o.crop((0, 0, W, y + 192 * z)).save(path)


if __name__ == '__main__':
    main()
    if len(sys.argv) > 1:
        sheet(sys.argv[1])
