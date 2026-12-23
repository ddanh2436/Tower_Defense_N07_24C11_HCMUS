"""Bo tru khi tai (map 7, 8): khung 70x130, 3 cap, cung quy uoc voi make_towers.py. Dau Sung Xoay la anh rieng de xoay.

Hinh dang nhin theo anh that trong r2/ref: gatling1 (sung sau nong), ciws1-2 (chom trang, be da giac), mortar1, mortartube1-2,
howitzer1 (coi, chan chong), avenger1-2, sam2 (hom ong phong), mine1 (ong rai min), claymore3 (min dia), horn1-2 (loa ken),
trench1, hesco1 (bao cat, ro da). python tools/make_arms.py xem.png: them mot to xem truoc."""

import math
import random
import sys

from pix import *
from make_towers import ST, WD, DW, BR, bricks, rocks, with_ground, build_frame

SD = ['5c4630', '8f7048', 'c4a066', 'ecd29a']  # thep son cat
SK = ['7a5f3e', 'a98a5a', 'd2b57e', 'f0dcae']  # bao cat
GM = ['1c2233', '39445a', '64728c', 'a9b6cb']  # thep sung
CO = ['4d5260', '757b88', 'a2a7b0', 'd0d3d6']  # be tong
WH = ['8089a0', 'b6bfcf', 'e2e7ee', 'ffffff']
RE = ['6b1f2c', 'b22d2d', 'df4a3c', 'f59a78']


def bag(c, x, y, w=7.4, h=3.9, a=0):
    c.ell(x, y, w, h, SK, ang=a, sep='4a3826')
    t = math.radians(a)
    c.px([(x + math.cos(t) * k, y + math.sin(t) * k + 0.4) for k in (-w + 2, w - 2)], '7a5f3e')


def sandbags(c, y, rows=2, half=22, seed=1):
    """vong bao cat nua truoc: hang duoi rong hon, xep so le"""
    r = random.Random(seed)
    for j in range(rows):
        n = 4 if j % 2 == 0 else 3
        for i in range(n):
            u = (i - (n - 1) / 2) / 1.9
            x = 35 + u * half
            bag(c, x, y - j * 6 + (1 - abs(u)) * 5, 7.6, 4, u * -14 + r.uniform(-3, 3))


def plate(c, pts, ramp=SD, r=3, bolts=()):
    c.poly(pts, ramp, r, sep=K)
    c.px(bolts, ramp[0])


def band(c, x0, x1, y):
    """soc do cua vuong quoc: phan biet tru minh voi may dich"""
    c.line(x0, y, x1, y, 'df4a3c', only=True)
    c.line(x0, y + 1, x1, y + 1, '8f2a30', only=True)


# ------------------------------------------------------------------ Sung Xoay
def gatling(lv, f, atk):
    c = C(70, 130)
    if lv == 1:
        c.poly([(23, 100), (47, 100), (53, 116), (17, 116)], ['4a3826', '6b5236', '8f7048', 'b39260'], 4, sep=None)
        for x in (24, 46):  # chan gia
            c.cap(35, 88, x, 112, 1.9, 1.7, GM, sep=K)
        c.cap(35, 86, 35, 112, 2.4, 2.4, GM, sep=K)
        c.poly([(46, 92), (58, 92), (58, 104), (46, 104)], ['3b4530', '59674a', '7f8f66', 'aab98a'], 2.5, sep=K)  # hom dan
        c.line(47, 96, 57, 96, 'de9f47', only=True)
        c.cap(47, 91, 39, 84, 1.4, 1.4, BR, sep=K)
        sandbags(c, 112, 2, 25, 3)
    elif lv == 2:
        plate(c, [(15, 100), (55, 100), (58, 119), (12, 119)], CO, 4)
        for x in (24, 35, 46):
            c.line(x, 102, x, 118, CO[0], only=True)
        plate(c, [(20, 86), (50, 86), (54, 101), (16, 101)], SD, 4, [(20, 98), (50, 98), (22, 89), (48, 89)])
        band(c, 18, 52, 94)
        c.ell(52, 92, 7.5, 7.5, ['3b4530', '59674a', '7f8f66', 'aab98a'], sep=K)  # trong dan
        c.ell(52, 92, 3, 3, GM, sep=K)
        c.cap(47, 88, 38, 78, 1.6, 1.5, BR, sep=K)
        c.poly([(28, 78), (42, 78), (44, 87), (26, 87)], GM, 3, sep=K)
        for x in (12, 58):
            bag(c, x, 119, 7, 4)
    else:
        plate(c, [(12, 103), (58, 103), (61, 120), (9, 120)], GM, 4, [(14 + i * 7, 112) for i in range(7)])
        plate(c, [(17, 95), (53, 95), (56, 104), (14, 104)], GM, 3)
        plate(c, [(20, 66), (50, 66), (55, 80), (53, 97), (17, 97), (15, 80)], ['39445a', '64728c', '8f9db4', 'c6d0de'], 4)  # be da giac
        for x0, y0, x1, y1 in ((21, 70, 31, 79), (39, 70, 49, 79), (20, 83, 31, 93), (39, 83, 50, 93)):
            c.poly([(x0, y0), (x1, y0), (x1, y1), (x0, y1)], ['39445a', '64728c', '8f9db4', 'c6d0de'], 1.5, sep='39445a')
        band(c, 17, 53, 81)
        c.poly([(24, 66), (24, 40), (28, 32), (35, 29), (42, 32), (46, 40), (46, 66)], WH, 7, sep=K)  # chom trang
        c.line(24, 45, 46, 45, 'b6bfcf', only=True)
        c.line(24, 58, 46, 58, 'b6bfcf', only=True)
        c.px([(26, 47), (44, 47), (26, 56), (44, 56)], '64728c')
        c.px([(35, 25), (35, 26), (35, 27), (35, 28)], 'df4a3c' if f % 6 < 3 else '8f2a30')
        for x in (11, 59):
            c.cap(x, 108, x, 96, 3.6, 3.6, GM, sep=K)
    rocks(c, [(13, 122, 3), (57, 123, 3.4)] if lv > 1 else [])
    return c


def gun(lv, k):
    """dau sung 72x72 huong PHAI, tam xoay (30,36); k = pha xoay cua cum nong"""
    c = C(72)
    L = [58, 62, 67][lv - 1]
    h = [4.2, 4.8, 5.4][lv - 1]
    body = GM if lv < 3 else ['39445a', '64728c', '8f9db4', 'c6d0de']
    # cum nong: ba nong thay duoc, sang toi doi nhau khi quay
    for i in range(3):
        y = 36 + (i - 1) * h * 0.68
        c.line(38, y, L, y, ['a9b6cb', '64728c', '39445a'][(i + k) % 3])
        c.line(38, y + 1, L, y + 1, ['64728c', '39445a', '1c2233'][(i + k) % 3])
    for x in (44, (44 + L) / 2 + 1):
        c.poly([(x, 36 - h), (x + 2.4, 36 - h), (x + 2.4, 36 + h + 0.6), (x, 36 + h + 0.6)], GM, 1.5, sep=K)
    c.poly([(L - 3, 36 - h - 0.6), (L + 1, 36 - h - 0.6), (L + 1, 36 + h + 1), (L - 3, 36 + h + 1)], GM, 1.5, sep=K)
    c.poly([(16, 36 - h - 2), (33, 36 - h - 2), (39, 36 - h), (39, 36 + h + 1), (33, 36 + h + 2.4), (16, 36 + h + 2)], body, 4, sep=K)
    c.line(18, 36 - h - 1, 33, 36 - h - 1, body[3], only=True)
    if lv == 1:
        c.cap(17, 33, 10, 30, 1.5, 1.4, DW, sep=K)  # tay cam
        c.cap(17, 39, 10, 42, 1.5, 1.4, DW, sep=K)
        c.ell(26, 40.5, 3.4, 3.4, GM, sep=K)
    if lv == 2:
        c.poly([(33, 23), (37, 24.5), (37, 47.5), (33, 49)], SD, 2, sep=K)  # la chan
        c.px([(35, 27), (35, 45)], '5c4630')
        c.ell(20, 36, 4.4, 4.4, GM, sep=K)
    if lv == 3:
        c.poly([(12, 27), (24, 27), (24, 45), (12, 45)], body, 3, sep=K)
        c.line(14, 36, 22, 36, 'df4a3c')
        c.ell(28, 28, 2.6, 2.6, ['24507a', '3f8fc4', '8fd6f2', 'f1fbff'], sep=K)  # mat ngam
    c.ell(30, 36, 2.6, 2.6, BR, sep=K)
    return c.outline().img()


# ------------------------------------------------------------------ Coi
def mortar(lv, f, atk):
    c = C(70, 130)
    rec = 4 if atk else 0
    if lv == 1:
        c.ell(35, 112, 24, 9, ['4a3826', '6b5236', '8f7048', 'a98a5a'], sep=None)
        c.ell(31, 111, 9, 4, GM, sep=K)
        c.cap(52, 113, 41, 90, 1.7, 1.5, GM, sep=K)
        c.cap(44, 115, 41, 90, 1.7, 1.5, GM, sep=K)
        c.cap(31, 109, 42 - rec * 0.3, 71 + rec, 4.4, 4.2, GM, sep=K)
        c.cap(40.5, 76 + rec, 42 - rec * 0.3, 71 + rec, 5.2, 5.2, GM, sep=K)
        c.ell(42.6 - rec * 0.3, 68.4 + rec, 3.6, 2, ['0c0f2a'] * 4, sep=None)
        c.cap(36, 93, 39, 90, 5.2, 5.2, SD, sep=K)
        for i in range(2):  # dan xep san
            c.cap(13 + i * 6, 107, 13 + i * 6, 98, 2.4, 1.2, ['3b4530', '59674a', '7f8f66', 'c5cf4d'], sep=K)
        sandbags(c, 114, 2, 25, 5)
    elif lv == 2:
        plate(c, [(11, 101), (59, 101), (62, 119), (8, 119)], CO, 5)
        band(c, 10, 60, 110)
        c.ell(35, 101, 20, 7, GM, sep=K)
        c.cap(50, 103, 42, 82, 2.2, 1.8, GM, sep=K)
        c.cap(22, 103, 34, 86, 2.2, 1.8, GM, sep=K)
        c.cap(31, 99, 42 - rec * 0.3, 66 + rec, 6.4, 5.8, SD, sep=K)
        c.cap(41, 71 + rec, 42.2 - rec * 0.3, 66 + rec, 7.2, 7.2, SD, sep=K)
        c.ell(43 - rec * 0.3, 62.6 + rec, 5, 2.8, ['0c0f2a'] * 4, sep=None)
        c.cap(35, 88, 38, 80, 7.4, 7.2, GM, sep=K)
        for i in range(3):
            c.cap(12 + i * 5.4, 114, 12 + i * 5.4, 102, 2.6, 1, ['3b4530', '59674a', '7f8f66', 'c5cf4d'], sep=K)
            c.line(11 + i * 5.4, 106, 14 + i * 5.4, 106, 'fdd179', only=True)
        bag(c, 57, 119, 7, 4)
    else:
        plate(c, [(9, 100), (61, 100), (65, 120), (5, 120)], CO, 5)
        for x in (20, 35, 50):
            c.line(x, 103, x, 119, CO[0], only=True)
        c.ell(35, 99, 27, 9, GM, sep=K)
        for i, x in enumerate((22, 40)):  # nong doi, ban so le
            q = rec if (f // 3) % 2 == i else rec * 0.4
            c.cap(x, 92, x + 9, 58 + q, 6.2, 5.6, ['39445a', '64728c', '8f9db4', 'c6d0de'], sep=K)
            c.cap(x + 7.6, 63 + q, x + 9.2, 57 + q, 7, 7, GM, sep=K)
            c.ell(x + 9.8, 53.6 + q, 4.8, 2.6, ['0c0f2a'] * 4, sep=None)
        plate(c, [(12, 84), (55, 84), (60, 97), (56, 105), (14, 105), (9, 97)], SD, 6, [(14, 101), (24, 102), (46, 102), (56, 101)])
        band(c, 11, 58, 94)
        c.poly([(27, 87), (41, 87), (42, 92), (26, 92)], ['14161f'] * 4, 1, sep=K)
        c.px([(30 + f % 6, 89), (31 + f % 6, 89)], '8fd6f2')
        rocks(c, [(8, 122, 3.6), (62, 122, 3.6)])
    if atk and f == 1:
        x, y = [(43, 62), (44, 56), (32, 47)][lv - 1]
        for r, rp in ((8, ['d9582a', 'ffa347', 'ffe08a', 'fff3cf']), (4.6, ['ffe08a', 'fff3cf', 'ffffff', 'ffffff'])):
            c.ell(x + 1, y - 4, r * 0.8, r, rp, sep=None)
    return c


# ------------------------------------------------------------------ Be Ten Lua
def pod(c, cx, y, w, h, cols, rows, ramp, atk, f, lean=6):
    """hom ong phong nghieng len: mat truoc thay mieng ong, than lui ra sau xuong duoi"""
    c.poly([(cx - w, y + h), (cx + w, y + h), (cx + w - 2, y + h + lean * 1.8), (cx - w + 2, y + h + lean * 1.8)], [ramp[0], ramp[0], ramp[1], ramp[1]], 3, sep=K)
    c.poly([(cx - w, y), (cx + w, y), (cx + w, y + h), (cx - w, y + h)], ramp, 3, sep=K)
    c.line(cx - w + 1, y + 1, cx + w - 1, y + 1, ramp[3], only=True)
    for i in range(cols):
        for j in range(rows):
            x = cx + (i - (cols - 1) / 2) * (2 * w - 2) / cols
            yy = y + h * (j + 0.5) / rows
            r = min((2 * w - 2) / cols, h / rows) * 0.42
            c.ell(x, yy, r, r, ['14161f'] * 4, sep=ramp[0])
            if atk and (i + j + f) % 3 == 0:
                c.ell(x, yy, r * 0.8, r * 0.8, ['d9582a', 'ffa347', 'ffe08a', 'fff3cf'], sep=None)
            else:
                c.ell(x, yy + 0.3, r * 0.6, r * 0.6, RE if (i + j) % 2 else WH, sep=None)


def sam(lv, f, atk):
    c = C(70, 130)
    if lv == 1:
        for x in (19, 51, 35):
            c.cap(35, 88, x, 116 if x != 35 else 119, 2.3, 2, GM, sep=K)
            c.ell(x, 117 if x != 35 else 120, 4, 2, GM, sep=K)
        c.poly([(28, 82), (42, 82), (43, 93), (27, 93)], SD, 3, sep=K)
        c.poly([(46, 98), (59, 98), (59, 110), (46, 110)], ['3b4530', '59674a', '7f8f66', 'aab98a'], 2.5, sep=K)
        c.flat([(48, 100), (55, 100), (55, 104), (48, 104)], '14161f', sep=K)
        c.px([(49 + f % 6, 102)], '8fd6f2')
        pod(c, 35, 56, 17, 15, 3, 1, SD, atk, f, 5)
        band(c, 19, 51, 72)
        for x in (12, 58):
            bag(c, x, 119, 6.4, 3.8)
    elif lv == 2:
        plate(c, [(11, 103), (59, 103), (62, 119), (8, 119)], CO, 4)
        c.ell(35, 102, 17, 6, GM, sep=K)
        c.poly([(28, 78), (42, 78), (46, 102), (24, 102)], SD, 4, sep=K)
        c.poly([(29, 84), (41, 84), (42, 95), (28, 95)], ['14161f', '1c2233', '39445a', '64728c'], 2, sep=K)
        c.px([(31 + (f * 2) % 9, 88), (33 + f % 6, 91)], '8fd6f2')
        for k in (-1, 1):  # hai hom hai ben nhu avenger
            pod(c, 35 + k * 17, 47, 12.5, 22, 2, 2, SD, atk, f + k, 6)
        c.poly([(27, 56), (43, 56), (43, 74), (27, 74)], GM, 3, sep=K)
        c.ell(35, 63, 5, 5, ['24507a', '3f8fc4', '8fd6f2', 'f1fbff'], sep=K)
        band(c, 25, 45, 100)
    else:
        plate(c, [(8, 104), (62, 104), (65, 120), (5, 120)], GM, 4, [(11 + i * 8, 113) for i in range(7)])
        for x in (10, 60):
            c.cap(x, 104, x, 116, 2.6, 2.6, SD, sep=K)
            c.ell(x, 119, 5.4, 2.6, GM, sep=K)
        c.cap(22, 104, 22, 74, 3, 2.6, GM, sep=K)
        c.cap(48, 104, 48, 74, 3, 2.6, GM, sep=K)
        plate(c, [(19, 88), (51, 88), (54, 105), (16, 105)], SD, 4)
        band(c, 18, 52, 97)
        pod(c, 35, 38, 26, 36, 3, 2, SD, atk, f, 9)
        for x in (18, 35, 52):
            c.line(x - 8.6, 57, x + 8, 57, SD[0], only=True)
        a = math.sin(2 * math.pi * f / 6)  # ang ten quay
        c.cap(35, 38, 35, 26, 1.8, 1.6, GM, sep=K)
        w = 4 + 8 * abs(math.cos(math.pi * f / 6))
        c.poly([(35 - w, 16), (35 + w, 16), (35 + w * 0.8, 26), (35 - w * 0.8, 26)], ['64728c', '8f9db4', 'c6d0de', 'f1f6f0'], 3, sep=K)
        c.px([(35 + a * w * 0.5, 21)], 'df4a3c')
    return c


# ------------------------------------------------------------------ Tram Min
def disc(c, x, y, r=7, lit=False):
    c.ell(x, y + 2, r, r * 0.5, ['3b4530', '4b563a', '59674a', '7f8f66'], sep=K)
    c.ell(x, y, r, r * 0.52, ['59674a', '7f8f66', 'a3b182', 'd4deb0'], sep=K)
    c.ell(x, y - 0.4, r * 0.42, r * 0.24, GM, sep='3b4530')
    c.px([(x, y - 1), (x + 1, y - 1)], 'ff5a4a' if lit else '8f2a30')


def sign(c, x, y):
    c.cap(x, y, x, y + 22, 1.4, 1.4, WD, sep=K)
    c.poly([(x, y - 13), (x + 10, y + 3), (x - 10, y + 3)], ['b9782f', 'e8b04a', 'fdd179', 'fff3cf'], 2, sep=K)
    c.line(x, y - 7, x, y - 2, K)
    c.line(x + 1, y - 7, x + 1, y - 2, K)
    c.px([(x, y), (x + 1, y)], K)


def mine(lv, f, atk):
    c = C(70, 130)
    lit = f % 6 < 2
    if lv == 1:
        c.poly([(16, 98), (52, 98), (54, 119), (14, 119)], WD, 3, sep=K)
        for y in (104, 111):
            c.line(15, y, 53, y, WD[0], only=True)
        c.poly([(18, 98), (18, 119), (22, 119), (22, 98)], DW, 1.5, sep=None)
        c.poly([(46, 98), (46, 119), (50, 119), (50, 98)], DW, 1.5, sep=None)
        c.poly([(18, 90), (50, 90), (52, 98), (16, 98)], ['3d3333'] * 4, 1, sep=K)
        for i, (x, y) in enumerate(((26, 94), (43, 94), (34, 88))):
            disc(c, x, y, 8, lit and i == 2)
        sign(c, 57, 84)
        bag(c, 12, 119, 6.4, 3.8)
    elif lv == 2:
        plate(c, [(11, 104), (59, 104), (62, 120), (8, 120)], CO, 4)
        plate(c, [(16, 84), (54, 84), (57, 105), (13, 105)], SD, 4, [(17, 101), (53, 101)])
        band(c, 15, 55, 97)
        for i in range(4):  # ong rai
            x = 21 + i * 9.4
            c.cap(x, 90, x - 1.5, 70, 4.3, 4.3, ['3b4530', '59674a', '7f8f66', 'aab98a'], sep=K)
            c.ell(x - 1.6, 67.6, 3.3, 1.9, ['0c0f2a'] * 4, sep=None)
            c.line(x - 4, 76, x + 2, 76, 'fdd179', only=True)
        disc(c, 20, 114, 7.4, lit)
        disc(c, 50, 114, 7.4, not lit)
    else:
        plate(c, [(8, 104), (62, 104), (65, 120), (5, 120)], GM, 4, [(11 + i * 8, 113) for i in range(7)])
        plate(c, [(12, 80), (58, 80), (62, 95), (59, 106), (11, 106), (8, 95)], SD, 6, [(13, 102), (57, 102), (24, 103), (46, 103)])
        band(c, 10, 60, 95)
        for j in range(2):
            for i in range(5 - j):
                x = 17 + i * 9 + j * 4.5
                y = 84 - j * 9
                c.cap(x, y, x - 1.6, y - 16, 4.2, 4.2, ['39445a', '64728c', '8f9db4', 'c6d0de'], sep=K)
                c.ell(x - 1.7, y - 18.4, 3.2, 1.8, ['0c0f2a'] * 4, sep=None)
                if (i + j) % 2 == 0:
                    c.ell(x - 1.7, y - 18, 2, 1.1, ['a3b182'] * 4, sep=None)
        c.cap(56, 80, 60, 50, 0.9, 0.6, GM, sep=None)
        c.px([(60, 48), (60, 49), (61, 48)], 'ff5a4a' if lit else '8f2a30')
        disc(c, 18, 116, 7.6, lit)
        disc(c, 35, 118, 7.6, not lit)
        disc(c, 52, 116, 7.6, lit)
    return c


# ------------------------------------------------------------------ Loa Vong
def horn(c, x, y, a, s, hot=False):
    """loa ken: mieng loe huong a do, co loa thu ve tam"""
    t = math.radians(a)
    ux, uy = math.cos(t), math.sin(t)
    rp = ['8f9db4', 'c6d0de', 'e2e7ee', 'ffffff'] if not hot else ['de9f47', 'fdd179', 'fff3cf', 'ffffff']
    c.poly(
        [
            (x - uy * 1.6, y + ux * 1.6),
            (x + ux * 9 * s - uy * 3 * s, y + uy * 9 * s + ux * 3 * s),
            (x + ux * 15 * s - uy * 8 * s, y + uy * 15 * s + ux * 8 * s),
            (x + ux * 15 * s + uy * 8 * s, y + uy * 15 * s - ux * 8 * s),
            (x + ux * 9 * s + uy * 3 * s, y + uy * 9 * s - ux * 3 * s),
            (x + uy * 1.6, y - ux * 1.6),
        ],
        rp,
        4 * s,
        sep=K,
    )
    c.ell(x + ux * 15 * s, y + uy * 15 * s, 3 * s, 8 * s, ['39445a', '64728c', '8f9db4', 'c6d0de'], ang=a, sep=K)
    c.ell(x + ux * 15.4 * s, y + uy * 15.4 * s, 1.5 * s, 4.6 * s, ['0c0f2a', '1c2233', '39445a', '39445a'], ang=a, sep=None)


def bellet(c, x, y, s, sw=0):
    c.poly([(x - 3 * s, y), (x + 3 * s, y), (x + 4.6 * s + sw, y + 7 * s), (x + 6.6 * s + sw, y + 10 * s), (x - 6.6 * s + sw, y + 10 * s), (x - 4.6 * s + sw, y + 7 * s)], ['7a4a22', 'b9782f', 'e8b04a', 'fff0b8'], 3 * s, sep=K)
    c.line(x - 6 * s + sw, y + 9 * s, x + 6 * s + sw, y + 9 * s, '7a4a22', only=True)
    c.ell(x + sw * 1.4, y + 11 * s, 1.8 * s, 1.8 * s, GM, sep=K)


def speaker(lv, f, atk):
    c = C(70, 130)
    top = [62, 52, 44][lv - 1]
    sw = math.sin(2 * math.pi * f / 6) * 1.2
    if lv == 1:
        c.cap(35, 116, 35, top - 4, 2.8, 2.4, WD, sep=K)
        for k in (-1, 1):
            c.line(35, top + 12, 35 + k * 17, 118, '3a4458')
            bag(c, 35 + k * 13, 118, 7, 4)
        bag(c, 35, 120, 7.6, 4.2)
        horn(c, 33, top + 5, 180, 1.15)
        horn(c, 37, top + 5, 0, 1.15)
        c.poly([(30, top), (40, top), (40, top + 10), (30, top + 10)], SD, 2, sep=K)
        bellet(c, 35, top + 14, 1, sw)
    else:
        plate(c, [(14, 106), (56, 106), (59, 120), (11, 120)], CO, 4)
        if lv == 2:
            c.cap(35, 108, 35, top - 2, 3, 2.6, GM, sep=K)
            for k in (-1, 1):
                c.cap(35 + k * 15, 108, 35, top + 26, 1.5, 1.3, GM, sep=K)
        else:  # cot gian thep
            for k in (-1, 1):
                c.cap(35 + k * 13, 107, 35 + k * 5, top - 2, 1.9, 1.7, GM, sep=K)
            for i in range(5):
                y0, y1 = 104 - i * 11, 93 - i * 11
                w0, w1 = 12.4 - i * 1.6, 10.8 - i * 1.6
                c.line(35 - w0, y0, 35 + w1, y1, '64728c')
                c.line(35 + w0, y0, 35 - w1, y1, '39445a')
                c.line(35 - w1, y1, 35 + w1, y1, '8f9db4')
        plate(c, [(19, 92), (51, 92), (53, 107), (17, 107)], SD, 3, [(20, 104), (50, 104)])
        band(c, 18, 52, 101)
        for i in range(5):  # den bao am luong
            c.line(24 + i * 5, 98 - (i * 3 + f) % 4, 24 + i * 5, 98, ['a6b04f', 'c5cf4d', 'fdd179', 'eb9661', 'df4a3c'][i], only=True)
        for k in (-1, 1):
            horn(c, 35 + k * 3, top + 17, 90 - k * 78, 1.05)
            horn(c, 35 + k * 3, top + 3, 90 - k * 104, 1.2)
        if lv == 3:
            horn(c, 35, top - 4, -90, 0.95)
        c.poly([(29, top), (41, top), (41, top + 20), (29, top + 20)], SD, 2.5, sep=K)
        bellet(c, 35, top + 5, 1.1 if lv == 2 else 1.25, sw)
        rocks(c, [(12, 122, 3.4), (58, 122, 3.6)])
    return c


ALL = dict(gatling=gatling, mortar=mortar, sam=sam, mine=mine, speaker=speaker)


def shots():
    c = C(30, 14)  # ten lua: than trang, vay do
    c.poly([(4, 5), (21, 5), (27, 7), (21, 9), (4, 9)], WH, 2, sep=None)
    c.line(20, 5, 20, 9, 'df4a3c')
    c.line(21, 5, 25, 7, 'df4a3c')
    c.line(21, 9, 25, 7, 'b22d2d')
    c.poly([(3, 5), (8, 5), (4, 1), (1, 1)], RE, 1, sep=K)
    c.poly([(3, 9), (8, 9), (4, 13), (1, 13)], RE, 1, sep=K)
    c.outline().img().save(f'{OUT}/shot_missile.png')
    c = C(16)  # dan coi: than giot nuoc, duoi canh
    c.ell(9.5, 7.5, 4.4, 3.3, ['3b4530', '59674a', '7f8f66', 'c5cf4d'], sep=None)
    c.cap(6, 7.5, 2.6, 7.5, 1.6, 1, GM, sep=None)
    c.line(2, 4.6, 2, 10.6, 'a9b6cb')
    c.line(3, 5, 3, 10, '64728c')
    c.px([(14, 7), (14, 8)], 'de9f47')
    c.outline().img().save(f'{OUT}/shot_shell.png')
    fr = []
    for lit in (False, True):
        c = C(32, 24)
        disc(c, 16, 11, 10, lit)
        for a in range(0, 360, 60):
            t = math.radians(a)
            c.px([(16 + math.cos(t) * 7.4, 11 + math.sin(t) * 3.8)], '3b4530')
        c.outline()
        if lit:
            c.px([(15, 9), (16, 9), (17, 9), (15, 10), (16, 10), (17, 10), (16, 8)], 'ff5a4a')
            c.px([(16, 9)], 'ffe6d8')
        fr.append(c.img())
    strip(fr).save(f'{OUT}/mine.png')


def main():
    for n, fn in ALL.items():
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
        strip([gun(lv, 0), gun(lv, 1)]).save(f'{OUT}/gun{lv}.png')
    shots()


def sheet(path, z=3):
    o = Image.new('RGBA', (70 * z * 9, 130 * z * 2), (204, 164, 110, 255))

    def put(im, x, y):
        o.alpha_composite(im.resize((im.width * z, im.height * z), 0), (int(x * z), int(y * z)))

    for i, n in enumerate(ALL):
        for lv in (1, 2, 3):
            im = Image.open(f'{OUT}/{n}{lv}_idle.png').crop((0, 0, 70, 130))
            if n == 'gatling':
                g = Image.open(f'{OUT}/gun{lv}.png').crop((0, 0, 72, 72)).rotate(18, center=(30, 36))
                b = Image.new('RGBA', (110, 130))
                b.alpha_composite(im)
                b.alpha_composite(g, (5, 100 - [18, 24, 30][lv - 1] - 36))
                im = b
            k = i * 3 + lv - 1
            put(im, (k % 9) * 70, (k // 9) * 130)
    for i, n in enumerate(('shot_missile', 'shot_shell', 'mine')):
        put(Image.open(f'{OUT}/{n}.png'), 70 * 6 + 10 + i * 60, 190)
    o.save(path)


if __name__ == '__main__':
    main()
    if len(sys.argv) > 1:
        sheet(sys.argv[1])
