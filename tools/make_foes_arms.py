"""Doan May Cam (map 7, 8): 7 loai quai may, moi loai 3 huong x 6 khung di + 6 khung no.

Hinh dang nhin theo anh that trong r2/ref (tank2, apc1-2, robot1-2, radar1, antenna1, airship3, quad1), nhung la may hu cau:
khong phu hieu, khong chu, mat do. Mat truoc bit kin, mat sau lo dong co do cam de biet ban vao dau.
python tools/make_foes_arms.py xem.png: them mot to xem truoc."""

import math
import random
import sys

from pix import *

OL = ['2d3527', '4b563a', '6f7b50', '9aa570']  # thep son xam xanh
OD = ['20261f', '343d2d', '4f5a3c', '727d52']
ST = ['1f2536', '3a4458', '5f6c84', '97a4b8']
RB = ['14161f', '23262f', '3a3f49', '5a606b']  # cao su, xich
HOT = ['8a2f1c', 'd9582a', 'ffa347', 'ffe08a']
EYE = ['7a1420', 'd8262e', 'ff5a4a', 'ffc0a0']


def eye(c, x, y, r=1.6, f=0):
    c.ell(x, y, r, r, EYE, sep=K, amb=0.25)
    c.px([(x - 0.4, y - 0.6)], 'ffe6d8' if f % 6 < 4 else 'ff8a78')


def track_side(c, x0, x1, y, r, f, wheels, lift=(3, 3)):
    """day xich nhin ngang: hai dau vat len, banh do giua"""
    pts = [(x0 + 2, y - r), (x1 - 2, y - r), (x1 + r * 0.6, y - r + lift[1]), (x1 - 3, y + r), (x0 + 4, y + r), (x0 - r * 0.6, y - r + lift[0])]
    c.poly(pts, RB, 2.5, sep=K)
    n = int((x1 - x0) / 3)
    for i in range(n):  # mat xich chay ve sau
        x = x0 + 3 + (i * 3 + f * 0.5) % (x1 - x0 - 6)
        c.px([(x, y + r - 0.4)], '5a606b')
        c.px([(x, y - r + 0.6)], '4a505b')
    for i in range(wheels):
        x = x0 + 5 + (x1 - x0 - 10) * i / max(1, wheels - 1)
        c.ell(x, y + 0.6, r * 0.62, r * 0.62, OD, sep='0c0f2a')
        c.px([(x, y + 0.6)], '9aa570')


def track_front(c, x0, x1, y0, y1, f):
    c.poly([(x0, y0), (x1, y0), (x1, y1), (x0, y1)], RB, 2, sep=K)
    for y in range(int(y0) + 1, int(y1), 3):
        q = y + f % 3
        if q < y1:
            c.line(x0 + 1, q, x1 - 1, q, '5a606b', only=True)


def rivets(c, pts, col='9aa570'):
    c.px(pts, col)


def grille(c, x0, y0, x1, y1, f, step=2):
    """khoang may ho: khe do cam nhap nhay"""
    c.flat([(x0, y0), (x1, y0), (x1, y1), (x0, y1)], '14161f', sep=K)
    for i, y in enumerate(range(int(y0) + 1, int(y1), step)):
        c.line(x0 + 1, y, x1 - 1, y, HOT[1 + (i + f // 2) % 3])


def fan(c, x, y, r, f, ry=0.34):
    """canh quat quay nhanh: ve sau vien, nua trong suot"""
    a = c.a.copy()
    dx, dy = (c.xx - x) / r, (c.yy - y) / (r * ry)
    d = dx * dx + dy * dy
    ang = np.arctan2(dy, dx) * 2 + f * 1.4
    m = d <= 1
    lit = np.cos(ang) > 0.25
    for sel, col, al in ((m & ~lit, (120, 134, 160), 110), (m & lit, (225, 234, 244), 170)):
        empty = sel & (a[..., 3] == 0)
        full = sel & (a[..., 3] > 0)
        a[empty] = (*col, al)
        a[full, :3] = (a[full, :3] * (1 - al / 330) + np.array(col) * al / 330).astype(np.uint8)
    rim = (d > 0.8) & (d <= 1.12) & (c.yy > y)
    a[rim & (a[..., 3] < 200)] = (*rgb('303843'), 190)
    c.a = a


# ------------------------------------------------------------------ Linh May: rô bốt xich nho mang sung (robot1, robot2)
def trooper(f, d):
    c = C(48)
    b = [0, 0, -0.5, 0, 0, 0.4][f]
    if d == 'S':
        c.cap(30, 28, 35, 12 + b, 0.7, 0.5, ST, sep=None)
        c.poly([(15, 26 + b), (33, 25 + b), (36, 29 + b), (35, 33), (14, 33)], OL, 3, sep=None)
        c.flat([(29, 26.5 + b), (34, 26.5 + b), (34, 30 + b), (29, 30 + b)], '14161f', sep=K)
        c.line(30, 28 + b, 33, 28 + b, HOT[1 + f % 3])
        track_side(c, 13, 36, 35.5, 5, f, 4, lift=(4, 4))
        c.cap(14, 35, 8.5, 29, 3, 2, RB, sep=K)  # canh tay xich truoc
        c.px([(14, 35), (13, 34)], '9aa570')
        c.cap(27, 26 + b, 23, 18 + b, 1.9, 1.6, ST, sep=K)
        c.poly([(12, 11 + b), (24, 10 + b), (26, 13 + b), (25, 19 + b), (12, 19 + b)], OL, 3, sep=K)
        c.line(14, 12 + b, 23, 11 + b, '9aa570', only=True)
        eye(c, 13.4, 15 + b, 2.6, f)
        c.cap(20, 23 + b, 6, 23.4 + b, 1.7, 1.2, ST, sep=K)
        c.px([(5, 23 + b)], '0c0f2a')
    else:
        back = d == 'U'
        c.cap(33, 26, 37, 9 + b, 0.7, 0.5, ST, sep=None)
        track_front(c, 10, 16, 24 if back else 25, 40, f if not back else 5 - f)
        track_front(c, 32, 38, 24 if back else 25, 40, f if not back else 5 - f)
        c.poly([(16, 24 + b), (32, 24 + b), (33, 36), (15, 36)], OL, 3, sep=K)
        if back:
            grille(c, 18, 27 + b, 30, 35, f)
            c.cap(24, 25 + b, 24, 19 + b, 2, 1.8, ST, sep=K)
            c.poly([(16, 10 + b), (32, 10 + b), (33, 13 + b), (32, 20 + b), (16, 20 + b), (15, 13 + b)], OL, 3, sep=K)
            c.poly([(20, 12.5 + b), (28, 12.5 + b), (28, 18 + b), (20, 18 + b)], ST, 2, sep=K)
            c.line(22, 14 + b, 26, 14 + b, '1f2536')
            c.line(22, 16 + b, 26, 16 + b, '1f2536')
        else:
            c.poly([(16, 30), (32, 30), (32, 36), (16, 36)], OD, 2, sep=K)
            c.px([(18, 33), (30, 33)], 'ffe08a')
            c.cap(24, 26 + b, 24, 19 + b, 2, 1.8, ST, sep=K)
            c.poly([(16, 10 + b), (32, 10 + b), (33, 13 + b), (32, 20 + b), (16, 20 + b), (15, 13 + b)], OL, 3, sep=K)
            c.line(17, 11 + b, 31, 11 + b, '9aa570', only=True)
            eye(c, 24, 15.4 + b, 3.4, f)
            c.cap(29, 24 + b, 29.6, 28.6 + b, 1.9, 1.7, ST, sep=K)
            c.ell(29.6, 29 + b, 1.1, 1.1, ['0c0f2a'] * 4, sep=None)
    return c.outline()


# ------------------------------------------------------------------ May Bay Con: bon canh quat, camera do treo bung
def quad(f, d):
    c = C(48)
    b = math.sin(2 * math.pi * f / 6) * 1.2
    y = 21 + b
    rot = [(10, y - 5, 7.4), (38, y - 5, 7.4), (8, y + 4, 8.6), (40, y + 4, 8.6)]
    if d == 'S':
        rot = [(12, y - 6, 7), (35, y - 6, 7), (10, y + 1, 8.4), (38, y + 1, 8.4)]
    for x, yy, r in rot:
        c.cap(24, y, x, yy + 2, 1.7, 1.3, ST, sep=None)
        c.cap(x, yy + 3, x, yy, 1.8, 1.6, OD, sep=K)
    if d == 'S':
        c.poly([(15, y - 2), (19, y - 5.5), (31, y - 5), (35, y - 1), (31, y + 4), (18, y + 4)], OL, 3.5, sep=K)
        c.line(20, y - 4, 30, y - 4, '9aa570', only=True)
        c.px([(33, y), (34, y)], 'ffa347')
        c.cap(20, y + 4, 19, y + 8, 1.6, 1.6, ST, sep=K)
        eye(c, 17.6, y + 8, 2.7, f)
    else:
        c.poly([(17, y - 4), (21, y - 6.5), (27, y - 6.5), (31, y - 4), (31, y + 3), (27, y + 6), (21, y + 6), (17, y + 3)], OL, 3.5, sep=K)
        if d == 'D':
            c.line(20, y - 5, 28, y - 5, '9aa570', only=True)
            eye(c, 24, y + 5.4, 3.6, f)
        else:
            c.poly([(20.5, y - 1), (27.5, y - 1), (27.5, y + 5), (20.5, y + 5)], ST, 2, sep=K)
            for i in range(3):
                c.px([(22 + i * 2, y + 1), (22 + i * 2, y + 3)], HOT[1 + (i + f) % 3])
    for k in (-1, 1):  # cang dap
        c.cap(24 + k * 6, y + 4, 24 + k * 8, y + 10, 0.8, 0.8, ST, sep=None)
        c.line(24 + k * 8 - 2, y + 11, 24 + k * 8 + 2, y + 11, '3a4458')
    c.outline()
    for i, (x, yy, r) in enumerate(rot):
        fan(c, x, yy - 1, r, f + i * 2)
    return c


# ------------------------------------------------------------------ Xe Tang (tank2): than thap, thap phao nem, vay ben, nong dai
def tank(f, d):
    c = C(64)
    b = [0, 0, -0.5, 0, 0, 0.5][f]
    if d == 'S':
        track_side(c, 7, 59, 47, 5.6, f, 7, lift=(3, 4))
        c.poly([(3, 40 + b), (12, 34.5 + b), (56, 34 + b), (61, 37 + b), (60, 43 + b), (5, 44 + b)], OL, 4, sep=K)
        c.poly([(9, 39.5 + b), (58, 39 + b), (58, 45.5 + b), (12, 46 + b)], OD, 2, sep=K)  # vay ben
        for x in range(15, 58, 7):
            c.line(x, 40 + b, x, 45 + b, '20261f', only=True)
            c.px([(x + 2, 41 + b)], '9aa570')
        c.px([(6, 41 + b), (7, 41 + b)], 'ffe08a')
        grille(c, 53, 35 + b, 60, 39 + b, f)
        c.cap(23, 27.5 + b, 1.5, 26.4 + b, 1.7, 1.5, ST, sep=K)  # nong
        c.cap(13, 27 + b, 8.5, 26.8 + b, 2.5, 2.5, ST, sep=K)
        c.poly([(16, 30 + b), (24, 22 + b), (43, 21 + b), (52, 24 + b), (53, 32 + b), (46, 35 + b), (20, 35 + b)], OL, 4.5, sep=K)
        c.line(25, 23 + b, 42, 22 + b, '9aa570', only=True)
        c.line(33, 23 + b, 31, 34 + b, '4b563a', only=True)
        c.poly([(47, 25 + b), (56, 25.5 + b), (56, 31 + b), (47, 32 + b)], OD, 2, sep=K)  # gio sau thap phao
        c.poly([(33, 17 + b), (41, 17 + b), (42, 21.5 + b), (32, 21.5 + b)], ST, 2, sep=K)
        eye(c, 33.4, 19 + b, 1.9, f)
        c.cap(46, 22 + b, 49, 9 + b, 0.6, 0.4, ST, sep=None)
    elif d == 'D':
        track_front(c, 9, 18, 34, 54, f)
        track_front(c, 46, 55, 34, 54, f)
        c.poly([(15, 32 + b), (49, 32 + b), (53, 42 + b), (51, 49), (13, 49), (11, 42 + b)], OL, 4.5, sep=K)
        c.poly([(13, 43 + b), (51, 43 + b), (50, 50), (14, 50)], OD, 3, sep=K)
        c.line(12, 42 + b, 52, 42 + b, '9aa570', only=True)
        for x in (17, 46):
            c.flat([(x, 45), (x + 2, 45), (x + 2, 47), (x, 47)], 'ffe08a', sep=K)
        c.poly([(12, 29 + b), (20, 20 + b), (44, 20 + b), (52, 29 + b), (45, 37 + b), (19, 37 + b)], OL, 5, sep=K)
        c.line(21, 21 + b, 43, 21 + b, '9aa570', only=True)
        c.line(32, 22 + b, 32, 30 + b, '4b563a', only=True)
        c.poly([(36, 15 + b), (45, 15 + b), (46, 21 + b), (35, 21 + b)], ST, 2, sep=K)
        eye(c, 40.4, 18 + b, 2.3, f)
        eye(c, 21, 28 + b, 1.6, f + 3)
        c.cap(32, 31 + b, 32, 48 + b, 2.7, 2.9, ST, sep=K)
        c.ell(32, 41 + b, 3.6, 2.4, ST, sep=K)
        c.ell(32, 49.4 + b, 3, 2.6, ST, sep=K)
        c.ell(32, 49.8 + b, 1.7, 1.4, ['0c0f2a'] * 4, sep=None)
    else:
        c.cap(32, 22 + b, 32, 7 + b, 1.9, 1.7, ST, sep=None)
        c.cap(32, 13 + b, 32, 11 + b, 2.6, 2.6, ST, sep=K)
        track_front(c, 9, 18, 32, 54, 5 - f)
        track_front(c, 46, 55, 32, 54, 5 - f)
        c.poly([(14, 31 + b), (50, 31 + b), (53, 37 + b), (52, 50), (12, 50), (11, 37 + b)], OL, 4, sep=K)
        grille(c, 17, 38 + b, 47, 47, f)
        c.line(32, 38 + b, 32, 47, '20261f')
        for x in (14, 50):
            c.ell(x, 43, 1.5, 2, EYE, sep=K)
        c.poly([(15, 27 + b), (21, 20 + b), (43, 20 + b), (49, 27 + b), (46, 35 + b), (18, 35 + b)], OL, 4.5, sep=K)
        c.poly([(20, 26 + b), (44, 26 + b), (44, 34 + b), (20, 34 + b)], OD, 2, sep=K)
        for x in range(23, 44, 4):
            c.line(x, 27 + b, x, 33 + b, '727d52', only=True)
        c.poly([(37, 15 + b), (45, 15 + b), (46, 20.5 + b), (36, 20.5 + b)], ST, 2, sep=K)
        c.cap(20, 21 + b, 17, 9 + b, 0.6, 0.4, ST, sep=None)
        for i in range(3):  # khoi xa
            q = (f + i * 2) % 6
            c.ell(24 + i * 8, 33 + b - q * 0.0, 0.1, 0.1, ST, sep=None)
    return c.outline()


# ------------------------------------------------------------------ Xe Cho Quan (apc1, apc2): hop thep, mui doc, cua sau lon
def apc(f, d):
    c = C(64)
    b = [0, 0, -0.5, 0, 0, 0.5][f]
    if d == 'S':
        track_side(c, 8, 57, 47, 5.6, f, 5, lift=(4, 3))
        c.poly([(4, 37 + b), (15, 23 + b), (56, 22 + b), (59, 25 + b), (59, 42 + b), (6, 43 + b)], OL, 5, sep=K)
        c.line(16, 24 + b, 56, 23 + b, '9aa570', only=True)
        c.line(15, 24 + b, 13, 42 + b, '4b563a', only=True)
        c.poly([(17, 29 + b), (30, 29 + b), (30, 37 + b), (17, 37 + b)], OD, 2, sep=K)
        c.poly([(33, 29 + b), (46, 29 + b), (46, 37 + b), (33, 37 + b)], OD, 2, sep=K)
        for x in (19, 28, 35, 44):
            c.px([(x, 31 + b), (x, 35 + b)], '9aa570')
        c.poly([(9, 40 + b), (58, 39.5 + b), (58, 44 + b), (10, 44.5 + b)], OD, 1.5, sep=K)
        c.flat([(9, 32 + b), (12.5, 28 + b), (13, 32 + b)], '14161f', sep=K)
        c.px([(6, 38 + b), (7, 38 + b)], 'ffe08a')
        c.line(57, 27 + b, 57, 40 + b, HOT[1 + f % 3])
        c.poly([(25, 16 + b), (37, 16 + b), (39, 22 + b), (23, 22 + b)], OL, 3, sep=K)
        c.cap(26, 18.4 + b, 13, 17.6 + b, 1.2, 1, ST, sep=K)
        eye(c, 27, 19 + b, 1.8, f)
        c.cap(50, 22 + b, 53, 7 + b, 0.6, 0.4, ST, sep=None)
    elif d == 'D':
        track_front(c, 10, 18, 36, 54, f)
        track_front(c, 46, 54, 36, 54, f)
        c.poly([(16, 21 + b), (48, 21 + b), (53, 38 + b), (52, 47), (12, 47), (11, 38 + b)], OL, 5, sep=K)
        c.line(17, 22 + b, 47, 22 + b, '9aa570', only=True)
        c.poly([(15, 27 + b), (49, 27 + b), (51, 37 + b), (13, 37 + b)], OL, 4, sep=K)
        c.flat([(19, 29 + b), (29, 29 + b), (28.6, 32 + b), (18.6, 32 + b)], '14161f', sep=K)
        c.flat([(35, 29 + b), (45, 29 + b), (45.4, 32 + b), (35.4, 32 + b)], '14161f', sep=K)
        c.line(20, 30 + b, 27, 30 + b, 'd8262e')
        c.line(36, 30 + b, 43, 30 + b, 'd8262e')
        c.poly([(13, 41 + b), (51, 41 + b), (50, 48), (14, 48)], OD, 3, sep=K)
        for x in (16, 45):
            c.flat([(x, 43), (x + 3, 43), (x + 3, 45.4), (x, 45.4)], 'ffe08a', sep=K)
        c.poly([(24, 14 + b), (40, 14 + b), (42, 21 + b), (22, 21 + b)], OL, 3, sep=K)
        eye(c, 36, 17.6 + b, 2, f)
        c.cap(28.5, 18 + b, 28.5, 24 + b, 1.5, 1.7, ST, sep=K)
        c.ell(28.5, 24.6 + b, 0.9, 0.9, ['0c0f2a'] * 4, sep=None)
    else:
        track_front(c, 10, 18, 36, 54, 5 - f)
        track_front(c, 46, 54, 36, 54, 5 - f)
        c.poly([(24, 15 + b), (40, 15 + b), (42, 21 + b), (22, 21 + b)], OL, 3, sep=None)
        c.poly([(14, 20 + b), (50, 20 + b), (53, 25 + b), (52, 50), (12, 50), (11, 25 + b)], OL, 5, sep=K)
        c.line(15, 21 + b, 49, 21 + b, '9aa570', only=True)
        c.poly([(18, 26 + b), (46, 26 + b), (47, 49), (17, 49)], ['3b2a26', '6e4a34', 'a06a42', 'd39a5a'], 3, sep=K)  # cua tham mau gi, biet la mat sau
        c.line(20, 32 + b, 44, 32 + b, '3b2a26', only=True)
        c.line(20, 42, 44, 42, '3b2a26', only=True)
        c.flat([(29, 35 + b), (35, 35 + b), (35, 39 + b), (29, 39 + b)], '14161f', sep=K)
        c.line(30, 37 + b, 34, 37 + b, HOT[1 + f % 3])
        for x in (14, 50):
            c.ell(x, 31 + b, 1.4, 1.8, EYE, sep=K)
            c.line(x, 40, x, 46, '4b563a', only=True)
        c.cap(47, 20 + b, 50, 7 + b, 0.6, 0.4, ST, sep=None)
    return c.outline()


# ------------------------------------------------------------------ Xe Pha Song (antenna1, radar1): thung xe mang cot anten va tam phat song
def jammer(f, d):
    c = C(64)
    b = [0, 0, -0.5, 0, 0, 0.5][f]
    RD = ['4a1c22', '8a2b2e', 'c9473c', 'f08a62']
    sw = [-1, -0.4, 0.4, 1, 0.4, -0.4][f] * 3  # tam anten quay qua lai

    def mast(x, top, panel):
        c.cap(x, 30 + b, x, top + 8, 1.8, 1.4, ST, sep=K)
        for k in (-1, 1):
            c.line(x, top + 14, x + k * 9, 30 + b, '5f6c84')
        w = panel + abs(sw) * -0.6
        c.poly([(x - w, top), (x + w, top), (x + w, top + 13), (x - w, top + 13)], RD, 3, sep=K)
        for i in range(int(-w) + 2, int(w), 4):  # luoi chan tu
            c.line(x + i, top + 2, x + i, top + 11, '4a1c22', only=True)
            c.px([(x + i + 1, top + 3 + (i + f) % 3 * 3)], 'ffc0a0')
        c.line(x - w + 1, top + 6.5, x + w - 1, top + 6.5, '4a1c22', only=True)

    if d == 'S':
        track_side(c, 8, 57, 48, 5, f, 5, lift=(3, 3))
        c.poly([(4, 41 + b), (10, 34 + b), (56, 33 + b), (59, 37 + b), (58, 44 + b), (6, 45 + b)], OL, 4, sep=K)
        c.poly([(9, 35 + b), (13, 26 + b), (25, 26 + b), (25, 38 + b), (9, 38 + b)], OL, 3, sep=K)
        c.flat([(11, 33 + b), (14, 28 + b), (18, 28 + b), (18, 33 + b)], '14161f', sep=K)
        eye(c, 14.5, 31 + b, 1.5, f)
        c.poly([(30, 27 + b), (56, 27 + b), (56, 40 + b), (30, 40 + b)], OD, 3, sep=K)
        for x in range(34, 56, 5):
            c.line(x, 28 + b, x, 39 + b, '20261f', only=True)
        grille(c, 50, 31 + b, 56, 37 + b, f)
        mast(40, 5 + b, 9)
    else:
        back = d == 'U'
        track_front(c, 11, 19, 36, 54, 5 - f if back else f)
        track_front(c, 45, 53, 36, 54, 5 - f if back else f)
        c.poly([(15, 30 + b), (49, 30 + b), (52, 38 + b), (51, 49), (13, 49), (12, 38 + b)], OL, 4, sep=K)
        if back:
            c.poly([(17, 27 + b), (47, 27 + b), (47, 47), (17, 47)], OD, 3, sep=K)
            grille(c, 21, 36 + b, 43, 45, f)
            c.px([(20, 30 + b), (44, 30 + b)], 'd8262e')
        else:
            c.poly([(18, 27 + b), (46, 27 + b), (49, 37 + b), (15, 37 + b)], OL, 3, sep=K)
            c.flat([(20, 30 + b), (44, 30 + b), (45, 34 + b), (19, 34 + b)], '14161f', sep=K)
            eye(c, 26, 32 + b, 1.6, f)
            eye(c, 38, 32 + b, 1.6, f + 3)
            c.poly([(14, 41 + b), (50, 41 + b), (49, 48), (15, 48)], OD, 2, sep=K)
            for x in (17, 44):
                c.flat([(x, 43), (x + 3, 43), (x + 3, 45), (x, 45)], 'ffe08a', sep=K)
        mast(32, 6 + b, 13)
    c.outline()
    r = 2.5 + (f % 3) * 2.5  # song phat ra tu anten
    x0, y0 = (40, 11 + b) if d == 'S' else (32, 12 + b)
    w = 11 if d == 'S' else 15
    for k in (-1, 1):
        for a in np.linspace(-0.7, 0.7, 7):
            c.px([(x0 + k * (w + r * math.cos(a)), y0 + r * 1.6 * math.sin(a))], ['ff5a4a', 'ff8a6a', 'c9473c'][f % 3])
    return c


# ------------------------------------------------------------------ trum: Phao Dai Xich
def fortress(f, d):
    c = C(96)
    b = [0, 0, -0.6, 0, 0, 0.6][f]
    if d == 'S':
        track_side(c, 6, 46, 76, 8, f, 4, lift=(5, 3))
        track_side(c, 48, 90, 76, 8, f, 4, lift=(3, 5))
        c.poly([(3, 66 + b), (12, 54 + b), (86, 52 + b), (93, 57 + b), (92, 70 + b), (6, 72 + b)], OL, 6, sep=K)
        c.poly([(8, 64 + b), (90, 63 + b), (90, 72 + b), (12, 73 + b)], OD, 3, sep=K)
        for x in range(16, 90, 9):
            c.line(x, 65 + b, x, 71 + b, '20261f', only=True)
            c.px([(x + 3, 66 + b)], '9aa570')
        grille(c, 80, 54 + b, 92, 62 + b, f)
        c.poly([(26, 53 + b), (31, 38 + b), (78, 36 + b), (83, 41 + b), (82, 54 + b)], OL, 6, sep=K)  # tang giua
        c.line(32, 39 + b, 77, 37 + b, '9aa570', only=True)
        for x in (52, 62, 72):
            c.flat([(x, 43 + b), (x + 5, 43 + b), (x + 5, 47 + b), (x, 47 + b)], '14161f', sep=K)
            c.line(x + 1, 45 + b, x + 4, 45 + b, 'ffa347')
        c.cap(34, 45 + b, 1, 43 + b, 4.2, 3.6, ST, sep=K)  # phao chinh
        c.cap(9, 43.4 + b, 3, 43 + b, 5, 5, ST, sep=K)
        c.ell(1.6, 43 + b, 1.6, 3, ['0c0f2a'] * 4, sep=None)
        c.cap(26, 44.6 + b, 19, 44.2 + b, 5.2, 5.2, ST, sep=K)
        c.poly([(28, 52 + b), (31, 37 + b), (42, 36 + b), (45, 53 + b)], OL, 5, sep=K)
        c.poly([(44, 36 + b), (47, 24 + b), (66, 23 + b), (70, 36 + b)], OL, 4, sep=K)  # dai chi huy
        c.flat([(46.5, 28 + b), (56, 27.5 + b), (56, 31 + b), (46, 31.5 + b)], '14161f', sep=K)
        c.line(47, 29.6 + b, 55, 29.2 + b, 'ff5a4a')
        eye(c, 49 + f % 6, 29.5 + b, 1.5, f)
        for x in (73, 79):  # ong khoi
            c.cap(x, 37 + b, x, 26 + b, 2.4, 2.6, ST, sep=K)
            c.ell(x, 25 + b, 2.2, 1.2, ['0c0f2a'] * 4, sep=None)
        c.cap(60, 24 + b, 60, 10 + b, 0.9, 0.6, ST, sep=None)
        c.poly([(54, 13 + b), (66, 13 + b), (64, 17 + b), (56, 17 + b)], ST, 2, sep=K)
    elif d == 'D':
        track_front(c, 7, 24, 54, 84, f)
        track_front(c, 72, 89, 54, 84, f)
        c.poly([(16, 48 + b), (80, 48 + b), (87, 64 + b), (84, 78), (12, 78), (9, 64 + b)], OL, 7, sep=K)
        c.poly([(12, 66 + b), (84, 66 + b), (82, 80), (14, 80)], OD, 4, sep=K)
        for x in range(20, 80, 8):  # rang ui
            c.poly([(x - 3, 74), (x + 3, 74), (x, 84)], ST, 2, sep=K)
        for x in (17, 74):
            c.flat([(x, 69), (x + 5, 69), (x + 5, 72), (x, 72)], 'ffe08a', sep=K)
        c.poly([(22, 48 + b), (29, 33 + b), (67, 33 + b), (74, 48 + b), (69, 60 + b), (27, 60 + b)], OL, 7, sep=K)
        c.line(30, 34 + b, 66, 34 + b, '9aa570', only=True)
        for k in (-1, 1):  # phao phu hai ben
            c.ell(48 + k * 29, 53 + b, 7, 6, OL, sep=K)
            c.cap(48 + k * 29, 55 + b, 48 + k * 29.5, 64 + b, 2, 1.8, ST, sep=K)
        c.poly([(33, 33 + b), (37, 20 + b), (59, 20 + b), (63, 33 + b)], OL, 4, sep=K)
        c.flat([(37, 25 + b), (59, 25 + b), (60, 29.5 + b), (36, 29.5 + b)], '14161f', sep=K)
        c.line(38, 27.5 + b, 58, 27.5 + b, 'd8262e')
        eye(c, 40 + [0, 4, 8, 12, 8, 4][f], 27.3 + b, 2.2, f)
        c.cap(66, 34 + b, 66, 22 + b, 2.6, 2.8, ST, sep=K)
        c.cap(30, 34 + b, 30, 22 + b, 2.6, 2.8, ST, sep=K)
        c.cap(48, 21 + b, 48, 8 + b, 0.9, 0.6, ST, sep=None)
        c.poly([(41, 11 + b), (55, 11 + b), (53, 15 + b), (43, 15 + b)], ST, 2, sep=K)
        c.cap(48, 47 + b, 48, 70 + b, 6, 6.4, ST, sep=K)
        c.ell(48, 60 + b, 7.6, 5, ST, sep=K)
        c.ell(48, 72 + b, 7, 6.2, ST, sep=K)
        c.ell(48, 73 + b, 4.4, 3.8, ['0c0f2a'] * 4, sep=None)
        c.ell(48, 73.6 + b, 2, 1.6, ['7a1420', 'd8262e', 'ff5a4a', 'ff5a4a'], sep=None)
    else:
        track_front(c, 7, 24, 52, 84, 5 - f)
        track_front(c, 72, 89, 52, 84, 5 - f)
        c.cap(48, 32 + b, 48, 10 + b, 3.6, 3.2, ST, sep=None)
        c.ell(48, 11 + b, 4.4, 3.4, ST, sep=K)
        c.poly([(16, 47 + b), (80, 47 + b), (86, 56 + b), (84, 81), (12, 81), (10, 56 + b)], OL, 6, sep=K)
        grille(c, 20, 57 + b, 76, 77, f, 3)  # khoang may ho hoac: ban vao day
        for x in (34, 48, 62):
            c.line(x, 57 + b, x, 77, '20261f')
            c.line(x + 1, 57 + b, x + 1, 77, '4b563a')
        for x in (14, 82):
            c.ell(x, 62 + b, 2, 2.8, EYE, sep=K)
        c.poly([(24, 48 + b), (30, 34 + b), (66, 34 + b), (72, 48 + b), (68, 55 + b), (28, 55 + b)], OL, 6, sep=K)
        c.line(31, 35 + b, 65, 35 + b, '9aa570', only=True)
        c.poly([(34, 34 + b), (37, 22 + b), (59, 22 + b), (62, 34 + b)], OL, 4, sep=K)
        c.poly([(42, 25 + b), (54, 25 + b), (54, 34 + b), (42, 34 + b)], OD, 2, sep=K)
        for x in (30, 66):
            c.cap(x, 40 + b, x, 22 + b, 2.8, 3, ST, sep=K)
            c.ell(x, 20.6 + b, 2.4, 1.3, HOT, sep=None)
        c.cap(56, 22 + b, 56, 9 + b, 0.9, 0.6, ST, sep=None)
    c.outline()
    if d != 'U':
        pass
    for i in range(2):  # khoi den tu ong xa
        q = (f + i * 3) % 6
        x = (73 + i * 6) if d == 'S' else (30 + i * 36)
        y = 24 if d == 'S' else 20
        if q < 5:
            c.ell(x + q * 0.7, y - 2 - q * 2.2 + b, 1.6 + q * 0.5, 1.4 + q * 0.4, ['23262f', '3a3f49', '5a606b', '7a808b'], sep=None)
    return c


# ------------------------------------------------------------------ trum: Tau Me, khi cau boc thep (airship3) tha may bay con
def mothership(f, d):
    c = C(96)
    b = math.sin(2 * math.pi * f / 6) * 1.4
    HU = ['39435a', '5d6a84', '8a98b0', 'c3cede']
    BL = ['2a3246', '414c64', '5f6c84', '8a98b0']
    y = 36 + b
    glow = HOT[2 + (f // 3) % 2]
    if d == 'S':
        c.poly([(76, y - 8), (92, y - 25), (95, y - 23), (90, y - 3)], OL, 3, sep=None)  # vay duoi
        c.poly([(76, y + 8), (92, y + 21), (95, y + 19), (90, y + 3)], OL, 3, sep=None)
        c.ell(46, y, 43, 18.5, HU, sep=None)
        c.poly([(80, y - 3), (94, y - 4), (94, y + 4), (80, y + 3)], OL, 2, sep=K)
        for x in (20, 34, 48, 62, 76):  # dai boc
            h = 18.5 * math.sqrt(max(0, 1 - ((x - 46) / 43) ** 2))
            for i in range(int(-h) + 1, int(h)):
                c.px([(x + 2.2 * (1 - (i / 19) ** 2), y + i)], '39435a' if i > -h * 0.3 else '5d6a84')
        c.line(10, y - 4, 80, y - 5, 'dfe7f0', only=True)
        c.poly([(3, y - 5), (10, y - 9), (14, y + 9), (6, y + 7)], OL, 3, sep=K)  # mui thep
        c.flat([(5, y - 2.5), (13, y - 3), (13.5, y + 1.5), (5, y + 1.5)], '14161f', sep=K)
        eye(c, 7.6 + [0, 1, 2, 3, 2, 1][f], y - 0.6, 1.8, f)
        c.poly([(24, y + 15), (68, y + 15), (65, y + 27), (30, y + 27)], OL, 4, sep=K)  # khoang treo
        c.flat([(38, y + 19), (60, y + 19), (59, y + 26), (38, y + 26)], '14161f', sep=K)
        c.flat([(39, y + 23.4), (59, y + 23.4), (58.6, y + 25.6), (39, y + 25.6)], glow)
        c.line(39, y + 21, 59, y + 21, 'd9582a')
        for x in (27, 31, 35):
            c.px([(x, y + 20), (x, y + 21)], 'ffe08a')
        pods = [(22, y + 19, 7), (74, y + 17, 7)]
    elif d == 'D':
        for k in (-1, 1):
            c.poly([(48 + k * 20, y - 8), (48 + k * 38, y - 20), (48 + k * 40, y - 16), (48 + k * 24, y)], OL, 3, sep=None)
        c.ell(48, y - 2, 30, 24, HU, sep=K)
        for r in (21, 12):
            for a in np.linspace(0, 2 * math.pi, 150):
                c.px([(48 + math.cos(a) * r * 1.22, y - 2 + math.sin(a) * r * 0.98)], '5d6a84')
        c.ell(48, y, 11, 9, OL, sep=K)
        c.flat([(39, y - 2.5), (57, y - 2.5), (57, y + 2.5), (39, y + 2.5)], '14161f', sep=K)
        c.line(40, y, 56, y, '7a1420')
        eye(c, 43 + [0, 3, 6, 9, 6, 3][f], y, 2.4, f)
        c.poly([(28, y + 18), (68, y + 18), (64, y + 30), (32, y + 30)], OL, 4, sep=K)
        c.flat([(37, y + 21), (59, y + 21), (58, y + 28), (38, y + 28)], '14161f', sep=K)
        c.flat([(38, y + 25.4), (58, y + 25.4), (57.6, y + 27.6), (38.4, y + 27.6)], glow)
        for x in (32, 63):
            c.px([(x, y + 22), (x, y + 23)], 'ffe08a')
        pods = [(17, y + 15, 9), (79, y + 15, 9)]
    else:
        c.ell(48, y - 1, 30, 23, HU, sep=None)
        for r in (21, 12):
            for a in np.linspace(0, 2 * math.pi, 150):
                c.px([(48 + math.cos(a) * r * 1.22, y - 1 + math.sin(a) * r * 0.95)], '5d6a84')
        c.poly([(28, y + 17), (68, y + 17), (64, y + 28), (32, y + 28)], OL, 4, sep=K)
        c.line(34, y + 22, 62, y + 22, '4b563a', only=True)
        for a in (-45, 45, 135, 225):  # bon vay duoi chu X
            t = math.radians(a)
            ux, uy = math.cos(t), math.sin(t) * 0.84
            c.poly([(48 + ux * 8 - uy * 3, y + uy * 8 + ux * 3), (48 + ux * 34 - uy * 4, y + uy * 34 + ux * 4), (48 + ux * 35 + uy * 4, y + uy * 35 - ux * 4), (48 + ux * 8 + uy * 3, y + uy * 8 - ux * 3)], OL, 3, sep=K)
        c.ell(48, y, 8, 7, ST, sep=K)
        c.ell(48, y, 5, 4.4, HOT, sep=K, amb=0.1 * (f % 3))
        pods = [(17, y + 15, 9), (79, y + 15, 9)]
    for x, yy, r in pods:
        c.cap(48 + (x - 48) * 0.7, yy - 5, x, yy, 1.8, 1.6, ST, sep=None)
        c.ell(x, yy + 1.4, r, r * 0.42, BL, sep=K)
        c.ell(x, yy, r - 1.6, r * 0.42 - 1, ['14161f'] * 4, sep=None)
    c.outline()
    for i, (x, yy, r) in enumerate(pods):
        fan(c, x, yy, r - 1.4, f + i * 2)
    return c


ALL = dict(trooper=trooper, quad=quad, tank=tank, apc=apc, jammer=jammer, fortress=fortress, mothership=mothership)


def death(name, base, d):
    """no tung manh: loe sang, vo doi, chay den roi tan"""
    w = base.size[0]
    k = w / 48
    rnd = random.Random(name + d)
    parts = [(rnd.uniform(-1, 1), rnd.uniform(-1.7, -0.4), rnd.uniform(1.4, 3.2), rnd.choice([OL, OD, ST, RB])) for _ in range(12)]
    fly = name in ('quad', 'mothership')
    cy = w * (0.46 if fly else 0.62)
    out = []
    for f in range(6):
        burnt = np.array(base).astype(float)
        burnt[..., :3] *= [1, 0.8, 0.55, 0.4, 0.34, 0.3][f]
        body = Image.fromarray(burnt.astype(np.uint8), 'RGBA')
        body = tilt(
            body,
            [0, 3, 7, 10, 12, 14][f] * (-1 if d == 'S' else 1) * (2.2 if fly else 1),
            dy=([-1, 2, 5, 9, 12, 14] if fly else [-1, 0, 1, 2, 3, 3])[f] * k,
            sy=[1.02, 0.98, 0.93, 0.86, 0.8, 0.76][f],
            pivot=(w / 2, w * 0.8),
        )
        body = dissolve(body, [0, 0, 0.12, 0.34, 0.62, 1.1][f], seed=len(name))
        c = C(w)
        for i, (vx, vy, s, rp) in enumerate(parts):
            if f == 0:
                continue
            x = w / 2 + vx * k * (3 + 4.4 * f)
            yy = min(cy + vy * k * 5.4 * f + k * 1.15 * f * f, w * 0.86)
            q = s * k * (1 - 0.13 * f)
            if q > 0.6:
                c.poly([(x - q, yy - q * 0.6), (x + q * 0.7, yy - q), (x + q, yy + q * 0.5), (x - q * 0.4, yy + q)], rp, 1.5, sep=None)
        c.outline()
        o = C(w)
        # qua cau lua roi khoi den
        if f < 3:
            for i in range(6):
                a = i * 1.05 + f
                r = [5, 9, 11][f] * k * 0.55
                o.ell(w / 2 + math.cos(a) * r * 0.9, cy + math.sin(a) * r * 0.6 - f * 2, r * 0.75, r * 0.7, [['ffa347', 'ffe08a', 'fff3cf', 'ffffff'], ['d9582a', 'ffa347', 'ffe08a', 'fff3cf'], ['3b2a26', '8a2f1c', 'd9582a', 'ffa347']][f], sep=None)
        else:
            for i in range(5):
                a = i * 1.3 + f
                r = [10, 9, 6][f - 3] * k * 0.5
                o.ell(w / 2 + math.cos(a) * r * 1.2, cy - (f - 1) * 3.4 * k + math.sin(a) * r * 0.8, r * 0.6, r * 0.55, ['1b1d26', '2c2f3a', '454a56', '646a76'], sep=None)
        im = Image.new('RGBA', (w, w))
        im.alpha_composite(body)
        sm = np.array(o.img())
        if f >= 3:
            sm[..., 3] = (sm[..., 3] * [0.8, 0.55, 0.28][f - 3]).astype(np.uint8)
        im.alpha_composite(Image.fromarray(sm, 'RGBA'))
        im.alpha_composite(c.img())
        out.append(im)
    return out


def main():
    for n, fn in ALL.items():
        for d in 'DUS':
            fr = [fn(f, d).img() for f in range(6)]
            strip(fr).save(f'{OUT}/{d}_{n}_Walk.png')
            strip(death(n, fr[0], d)).save(f'{OUT}/{d}_{n}_Death.png')


def sheet(path, z=4):
    o = Image.new('RGBA', (1900, 2100), (186, 150, 104, 255))
    y = 0
    for n in ALL:
        x = 0
        h = 0
        for d in 'DUS':
            im = Image.open(f'{OUT}/{d}_{n}_Walk.png')
            w = im.height
            q = z if w < 90 else 3
            for f in (0, 2):
                o.alpha_composite(im.crop((f * w, 0, f * w + w, w)).resize((w * q, w * q), 0), (x, y))
                x += w * q
            h = max(h, w * q)
        y += h
    o.crop((0, 0, 1900, y)).save(path)


if __name__ == '__main__':
    main()
    if len(sys.argv) > 1:
        sheet(sys.argv[1])
