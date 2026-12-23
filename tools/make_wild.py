"""Quai cua map 9 (Dam Lay) va 10 (Nui Lua): 3 huong (D/U/S, S quay TRAI) x Walk+Death x 6 khung.

Dang theo anh PD/CC0 (nguon ghi o README, muc "Anh tham khao"): ca sau song Nile, dia thuoc, coc thuong, ky nhong bien,
cua do Sally Lightfoot, rua mai go. Chay: python tools/make_wild.py [xem.png]"""

import math
import sys

from pix import *
from make_enemies import CH, death, ph

HIDE = ['303843', '44702d', '819447', 'a6b04f']  # da ca sau: olive
BELLY = ['734c44', 'a57855', 'bcad9f', 'fee1b8']
LEECH = ['4a2a22', '7a4228', 'b5622e', 'e0934a']
PALE = ['7a5859', 'b08a80', 'd8b8a4', 'f2dcc4']  # dia bam
TOAD = ['3d3333', '6b4a36', '8f6a45', 'b08d5c']
IGUANA = ['0c0f2a', '303843', '50505c', '7c7a80']
CRAB = ['5a1f33', 'b22d2d', 'df3532', 'eb9661']
SHELL = ['1f2430', '3d3b40', '636663', '87857c']
SKIN = ['303843', '50584a', '737a5c', '9a9c78']


def step(f, i, amp=2.4):
    """chan i: (dich ngang, nhac len)"""
    a = ph(f, i)
    return math.cos(a) * amp, max(0, math.sin(a)) * amp * 0.8


# ---------------------------------------------------------------- CA SAU: dai, thap, mom dai, hang gai lung
def croc(f, d):
    c = C(48)
    s = math.sin(ph(f))
    if d == 'S':
        for i, x in ((1, 21), (0, 34)):  # chan xa
            dx, up = step(f, i + 1)
            c.cap(x + 2, 32, x + 3 + dx, 37 - up, 2.2, 1.6, HIDE, sep=K, amb=-0.3)
        c.cap(30, 30, 40, 30 + s, 5.2, 2.8, HIDE, sep=None)  # duoi
        c.cap(40, 30 + s, 47, 28 - s * 2, 2.8, 0.8, HIDE, sep=None)
        c.ell(26, 30, 10.5, 6, HIDE, sep=K)
        c.ell(25, 33.6, 9, 2.4, BELLY, sep=None)
        c.cap(17, 29, 3, 31, 4.2, 2.0, HIDE, sep=K)  # dau va mom
        c.cap(14, 33, 3, 34.4, 1.8, 1.1, BELLY, sep=K)
        for x in range(4, 15, 2):
            c.px([(x, 33)], 'f1f6f0')
        c.ell(16.5, 24.6, 2.6, 2.4, HIDE, sep=K)  # u mat
        c.px([(16, 24), (16, 25)], 'fdd179')
        c.px([(15, 25)], K)
        c.px([(3, 29), (4, 29)], K)  # lo mui
        for k in range(8):
            x, y = 21 + k * 3, 24.4 + (k > 4) * (k - 4) * 1.3 + (k == 0) * 0.6
            c.flat([(x - 1.4, y + 1.4), (x, y - 1.2), (x + 1.4, y + 1.4)], '819447', sep=K)
        for i, x in ((0, 20), (1, 32)):  # chan gan, xoe ngang
            dx, up = step(f, i)
            c.cap(x, 32, x - 1 + dx, 38 - up, 2.6, 2, HIDE, sep=K)
            c.cap(x - 1 + dx, 38 - up, x - 4 + dx, 39 - up, 1.4, 1.1, HIDE, sep=K)
    else:
        front = d == 'D'
        for k, i in ((-1, 0), (1, 1)):  # bon chan xoe ngang
            dx, up = step(f, i)
            for y0, y1 in ((20, 18), (31, 33)):
                c.cap(24 + k * 5, y0, 24 + k * 12, y1 + dx * k * 0.8 - up, 2.6, 2, HIDE, sep=K)
                c.cap(24 + k * 12, y1 + dx * k * 0.8 - up, 24 + k * 13, y1 + 3 + dx * k * 0.8 - up, 1.8, 1.4, HIDE, sep=K)
        if front:  # duoi o xa (tren), dau o gan (duoi)
            c.cap(24, 18, 24 + s * 4, 9, 4.6, 2, HIDE, sep=None)
            c.cap(24 + s * 4, 9, 24 - s * 3, 3, 2, 0.8, HIDE, sep=None)
            c.ell(24, 23, 8, 10, HIDE, sep=K)
            for y in (10, 14, 18, 22, 26):
                for k in (-1, 1):
                    q = s * 3 if y < 12 else 0
                    c.flat([(24 + k * 2.6 - 1.3 + q, y + 1), (24 + k * 2.6 + q, y - 1.4), (24 + k * 2.6 + 1.3 + q, y + 1)],
                           'a6b04f', sep=K)
            c.ell(24, 31, 6.4, 5, HIDE, sep=K)  # so
            c.cap(24, 33, 24, 43, 4.6, 3.2, HIDE, sep=K)  # mom
            c.ell(24, 43.4, 3.6, 2.4, HIDE, sep=K)
            for y in range(34, 44, 2):
                c.px([(19.6 + (y - 34) * 0.14, y), (28.4 - (y - 34) * 0.14, y)], 'f1f6f0')
            c.px([(22, 43), (26, 43)], K)
            for k in (-1, 1):
                c.ell(24 + k * 4.6, 29, 2.6, 2.6, HIDE, sep=K)
                c.ell(24 + k * 4.6, 29.4, 1.3, 1.5, ['fdd179'] * 4, sep=None)
                c.px([(24 + k * 4.6, 29), (24 + k * 4.6, 30)], K)
        else:  # nhin tu sau: dau o xa, duoi ve phia nguoi xem
            c.cap(24, 17, 24, 7, 4, 2.6, HIDE, sep=None)
            for k in (-1, 1):
                c.ell(24 + k * 3.4, 12, 2.2, 2.2, HIDE, sep=K)
            c.ell(24, 23, 8.4, 9.6, HIDE, sep=K)
            c.cap(24, 29, 24 + s * 3, 37, 5.2, 2.8, HIDE, sep=None)
            c.cap(24 + s * 3, 37, 24 - s * 4, 45, 2.8, 0.8, HIDE, sep=None)
            for i, y in enumerate((17, 21, 25, 29, 33, 37)):
                q = s * 2 if y > 31 else 0
                for k in (-1, 1) if y < 31 else (0,):
                    c.flat([(24 + k * 2.8 - 1.5 + q, y + 1.4), (24 + k * 2.8 + q, y - 1.6), (24 + k * 2.8 + 1.5 + q, y + 1.4)],
                           'a6b04f', sep=K)
    return c.outline()


# ---------------------------------------------------------------- DIA: than dot, hai giac hut, bo kieu sau do
def leech(f, d, k=1.0):
    """lung: soc den giua hai hang dom xanh tren nen cam (hirud1); mat truoc: giac hut tron mo ra, ba ham, hang mat"""
    if d == 'S':
        return leech_side(f, k)
    c = C(48)
    hump = [0, 2, 5, 7, 4, 1][f]
    y0, way = (14, 1) if d == 'D' else (41, -1)  # pts[0] = duoi, pts[9] = dau
    pts = [(24 + math.sin(i / 9 * 2.6 * math.pi + ph(f)) * 3.4 * k, y0 + way * i * (2.35 - hump * 0.06) * k) for i in range(10)]
    y9 = sum(y for _, y in pts) / 10
    pts = [(x, y + 28 - y9) for x, y in pts]  # con nho van dung giua khung
    rad = [(2.4 + 4.2 * math.sin(math.pi * (0.16 + (1 - i / 9) * 0.7))) * k for i in range(10)]
    for i in range(9, -1, -1) if d == 'U' else range(10):
        (x, y), r = pts[i], rad[i]
        c.ell(x, y - r * 0.35, r, r * 0.86, LEECH, sep=LEECH[0])
    for i in range(1, 9):  # hoa van ve sau cung de dot ke khong de mat
        (x, y), r = pts[i], rad[i]
        c.px([(x, y - 1), (x, y)], '2a2320')
        c.px([(x - r * 0.55, y - 1), (x - r * 0.55, y), (x + r * 0.55, y - 1), (x + r * 0.55, y)], 'c5cf4d')
    if d == 'U':  # quay lung: chi thay dia bam o duoi
        c.ell(pts[0][0], pts[0][1] + 1, 4.2 * k, 2.8 * k, PALE, sep=K)
        return c.outline()
    hx, hy = pts[9]
    c.ell(hx, hy, 6.6 * k, 6 * k, PALE, sep=K)
    c.ell(hx, hy + 0.6, 4.3 * k, 3.9 * k, ['5a1f33', '8a2f3f', 'b8434a', 'd9666a'], sep=K)
    c.ell(hx, hy + 0.8, 2 * k, 1.9 * k, [K] * 4, sep=None)
    for a in (-90, 30, 150):  # ba ham
        c.px([(hx + math.cos(math.radians(a)) * 2.7 * k, hy + 0.8 + math.sin(math.radians(a)) * 2.5 * k)], 'fff3cf')
    for e in (-1, 1):
        c.px([(hx + e * 4 * k, hy - 5 * k), (hx + e * 4 * k, hy - 5 * k - 1)], 'fff3cf')
    return c.outline()


def leech_side(f, k):
    """nhin ngang (hirud1): bung day nam sat dat, co thuon dan va ngoc len, giac hut nho o dinh"""
    c = C(48)
    sway, hump = math.sin(ph(f)) * 2.2, [0, 1.5, 3, 4, 2.5, 1][f]
    ctrl = [(9 + sway, 15 - hump * 0.4), (12 + sway * 0.4, 31), (17, 41), (28, 37 - hump * 2), (41 - hump, 40)]
    n = 26
    pts = []
    for i in range(n):  # Bezier bac 4
        t = i / (n - 1)
        x, y = (sum(math.comb(4, j) * (1 - t) ** (4 - j) * t ** j * q[a] for j, q in enumerate(ctrl)) for a in (0, 1))
        r = 1.9 + 4.6 * math.sin(math.pi * min(1, t * 0.86 + 0.02)) ** 0.9
        pts.append((24 + (x - 24) * k, 41 + (y - 41) * k, r * k))
    def off(i, q):  # diem lech q lan ban kinh ve phia lung
        x, y, r = pts[i]
        a, z = pts[max(0, i - 1)], pts[min(n - 1, i + 1)]
        dx, dy = z[0] - a[0], z[1] - a[1]
        l = math.hypot(dx, dy)
        return x + dy / l * r * q, y - dx / l * r * q

    for q, w, col in ((0, 1, LEECH[0]), (0.16, 0.78, LEECH[1]), (0.34, 0.52, LEECH[2]), (0.6, 0.2, LEECH[3])):  # bung toi, lung sang
        for i in range(n):
            c.ell(*off(i, q), pts[i][2] * w, pts[i][2] * w, [col] * 4, sep=None)
    for i in range(2, n - 1, 3):  # vanh dot vuong goc voi than, dom xanh doc song lung
        c.px([off(i, q / 10) for q in range(-8, 9, 2)], LEECH[0])
        c.px([off(i + 1, 0.3)], 'c5cf4d')
        c.px([off(i + 1, -0.25)], '2a2320')
    hx, hy, _ = pts[0]
    c.ell(hx - 0.5, hy - 1, 3 * k, 2 * k, PALE, sep=K)
    c.px([(hx - 1, hy - 1)], '5a1f33')
    return c.outline()


def leechlet(f, d):
    return leech((f + 3) % 6, d, 0.8)


# ---------------------------------------------------------------- COC CHUA: mup, san sui, mat cam, co hong
def warts(c, x, y, rx, ry, n, seed):
    r = random.Random(seed)
    for _ in range(n):
        a, q = r.uniform(0, 6.28), math.sqrt(r.random()) * 0.82
        px, py = x + math.cos(a) * rx * q, y + math.sin(a) * ry * q
        s = r.uniform(1.4, 2.8)
        c.ell(px, py, s, s * 0.8, TOAD, sep='3d3333', amb=0.18)


def toad(f, d):
    c = C(96)
    up = [0, 2, 8, 11, 5, 0][f]  # nhay
    sq = [1.0, 0.92, 1.06, 1.02, 0.98, 0.9][f]
    y = 58 - up
    if d == 'S':
        c.cap(64, y + 10, 82, y + 4 + up * 0.6, 10, 8, TOAD, sep=K, amb=-0.1)  # dui sau
        c.cap(82, y + 4 + up * 0.6, 70, 82 - up * 0.3, 7, 4.4, TOAD, sep=K)
        c.cap(70, 82 - up * 0.3, 56, 84, 4, 2.6, TOAD, sep=K)
        c.ell(52, y, 27, 22 * sq, TOAD, ang=-14, sep=K)
        warts(c, 56, y - 4, 22, 15, 26, 3)
        c.ell(34, y - 6, 19, 15, TOAD, sep=K)  # dau
        c.ell(30, y + 8, 16, 8, BELLY, sep=K)  # hong
        c.line(16, y - 1, 38, y + 2, '3d3333')
        c.ell(52, y - 12, 9, 5, TOAD, ang=14, sep=K)  # tuyen mang tai
        c.ell(30, y - 18, 9, 8.4, TOAD, sep=K)
        c.ell(27, y - 18, 5.4, 5.6, ['b55945', 'de9f47', 'fdd179', 'fee1b8'], sep=K)
        c.cap(24, y - 18, 30, y - 18, 1.6, 1.6, [K] * 4, sep=None)
        c.cap(38, y + 8, 34, 82 - up * 0.5, 6, 4, TOAD, sep=K)  # chan truoc
        for t in (-6, 0, 5):
            c.cap(34, 82 - up * 0.5, 27 + t * 0.4, 84 - up * 0.5 + t * 0.25, 2, 1.2, TOAD, sep=K)
    else:
        for k in (-1, 1):
            c.ell(48 + k * 26, y + 12 + up * 0.5, 12, 14, TOAD, ang=k * 22, sep=K, amb=-0.1)
            c.cap(48 + k * 30, y + 20 + up, 48 + k * 34, 83, 5, 3.4, TOAD, sep=K)
            for t in (-4, 1, 6):
                c.cap(48 + k * 34, 83, 48 + k * (38 + t * 0.6), 85 + t * 0.2, 2, 1.2, TOAD, sep=K)
        c.ell(48, y + 2, 29, 23 * sq, TOAD, sep=K)
        if d == 'D':
            warts(c, 48, y - 6, 25, 9, 14, 4)
            c.ell(48, y + 2, 25, 14, TOAD, sep=None)
            c.ell(48, y + 14, 20, 10 + (f % 3), BELLY, sep=K)
            c.line(27, y + 4, 48, y + 8, '3d3333')
            c.line(48, y + 8, 69, y + 4, '3d3333')
            c.line(28, y + 5, 48, y + 9, '3d3333')
            c.line(48, y + 9, 68, y + 5, '3d3333')
            c.px([(43, y - 4), (44, y - 4), (52, y - 4), (53, y - 4)], '3d3333')
            for k in (-1, 1):
                c.ell(48 + k * 16, y - 14, 10, 9.6, TOAD, sep=K)
                c.ell(48 + k * 16, y - 13, 6.4, 6, ['b55945', 'de9f47', 'fdd179', 'fee1b8'], sep=K)
                c.cap(48 + k * 16 - 3.6, y - 13, 48 + k * 16 + 3.6, y - 13, 1.8, 1.8, [K] * 4, sep=None)
                c.px([(48 + k * 16 - 3, y - 17), (48 + k * 16 - 2, y - 17)], 'f1f6f0')
                c.cap(48 + k * 15, y + 8, 48 + k * 19, 82 - up * 0.4, 6.4, 4.4, TOAD, sep=K)
                for t in (-5, 0, 5):
                    c.cap(48 + k * 19, 82 - up * 0.4, 48 + k * 19 + t, 86 - up * 0.4, 2.2, 1.4, TOAD, sep=K)
        else:
            warts(c, 48, y, 25, 19, 48, 5)
            c.line(48, y - 16, 48, y + 18, '8f6a45')
            for k in (-1, 1):
                c.ell(48 + k * 16, y - 18, 8, 7, TOAD, sep=K)
                c.ell(48 + k * 13, y - 8, 6, 10, TOAD, ang=k * -30, sep=K, amb=0.12)
    return c.outline()


# ---------------------------------------------------------------- KY NHONG (Than Lan Than): den, gai gay, dom lua
def lizard(f, d):
    c = C(48)
    s = math.sin(ph(f))
    ember = ['b22d2d', 'eb9661', 'b55945']

    def spots(pts):
        for i, p in enumerate(pts):
            c.px([p, (p[0] + 1, p[1])], ember[(i + f) % 3])

    if d == 'S':
        for i, x in ((1, 20), (0, 31)):
            dx, up = step(f, i + 1, 3.4)
            c.cap(x + 1, 30, x + 2 + dx, 37 - up, 2.2, 1.3, IGUANA, sep=K, amb=-0.3)
        c.cap(31, 29, 39, 33 + s, 4, 2.2, IGUANA, sep=None)
        c.cap(39, 33 + s, 47, 30 - s * 3, 2.2, 0.7, IGUANA, sep=None)
        c.ell(25, 28.6, 9.4, 5.6, IGUANA, ang=-6, sep=K)
        c.cap(18, 27, 13, 23, 4.4, 4, IGUANA, sep=K)
        c.ell(11, 22.4, 5, 4.4, IGUANA, sep=K)  # dau mom tu
        c.ell(7.4, 23.8, 3, 2.6, IGUANA, sep=None)
        c.line(5, 25, 11, 26, K)
        c.px([(11, 20), (12, 20)], 'fdd179')
        c.px([(11, 21)], K)
        for k in range(9):
            x, y = 12 + k * 2.6, 18.2 + min(k, 3) * 1.5 + max(0, k - 5) * 1.1
            c.flat([(x - 1.2, y + 1.8), (x + 0.6, y - 1.8), (x + 1.4, y + 1.8)], 'bcad9f', sep=K)
        spots([(20, 29), (25, 31), (28, 27), (33, 30), (14, 26)])
        for i, x in ((0, 19), (1, 30)):
            dx, up = step(f, i, 3.4)
            c.cap(x, 31, x - 1 + dx, 38 - up, 2.6, 1.6, IGUANA, sep=K)
            c.cap(x - 1 + dx, 38 - up, x - 4 + dx, 39 - up, 1.1, 0.8, IGUANA, sep=K)
    else:
        front = d == 'D'
        for k, i in ((-1, 0), (1, 1)):
            dx, up = step(f, i, 3)
            for y0, y1 in ((23, 24), (30, 36)):
                c.cap(24 + k * 4, y0, 24 + k * 10.5, y1 + dx * k * 0.7 - up, 2.6, 1.6, IGUANA, sep=K)
                c.cap(24 + k * 10.5, y1 + dx * k * 0.7 - up, 24 + k * 11, y1 + 3.4 + dx * k * 0.7 - up, 1.2, 0.9, IGUANA, sep=K)
        if front:
            c.cap(24, 21, 24 + s * 5, 10, 3.4, 1.8, IGUANA, sep=None)
            c.cap(24 + s * 5, 10, 24 - s * 2, 4, 1.8, 0.7, IGUANA, sep=None)
            c.ell(24, 26, 7, 8.4, IGUANA, sep=K)
            c.ell(24, 33, 6.4, 5.6, IGUANA, sep=K)
            c.ell(24, 37, 4.6, 3.4, IGUANA, sep=None)
            c.line(21, 38, 27, 38, K)
            c.px([(22, 36), (26, 36)], K)
            for k in (-1, 1):
                c.ell(24 + k * 4.4, 31, 1.8, 1.8, ['fdd179'] * 4, sep=K)
                c.px([(24 + k * 4.4, 31)], K)
            for y in (15, 19, 23, 27):
                c.flat([(22.6, y + 1.6), (24, y - 2), (25.4, y + 1.6)], 'bcad9f', sep=K)
            spots([(20, 25), (27, 27), (19, 33), (27, 34)])
        else:
            c.ell(24, 17, 5, 4.6, IGUANA, sep=K)
            c.ell(24, 26, 7.4, 8.6, IGUANA, sep=K)
            c.cap(24, 32, 24 + s * 4, 39, 4, 2.2, IGUANA, sep=None)
            c.cap(24 + s * 4, 39, 24 - s * 4, 46, 2.2, 0.7, IGUANA, sep=None)
            for i, y in enumerate((14, 18, 22, 26, 30, 34)):
                c.flat([(22.6, y + 1.6), (24, y - 2), (25.4, y + 1.6)], 'bcad9f', sep=K)
            spots([(20, 23), (27, 25), (20, 30), (28, 31)])
    return c.outline()


# ---------------------------------------------------------------- CUA DUNG NHAM: mai ngang, hai cang, chan khop
def claw(c, x, y, k, opening):
    c.ell(x, y, 5, 4.4, CRAB, sep=K, amb=0.1)
    c.cap(x + k * 2, y - 2, x + k * 5.6, y - 5 - opening, 1.9, 0.8, CRAB, sep=K)
    c.cap(x + k * 3, y + 0.6, x + k * 6.6, y - 1.6 + opening * 0.3, 1.9, 0.8, CRAB, sep=K)


def crab(f, d):
    c = C(48)
    bob = [0, -1, 0, 0, -1, 0][f]
    op = [0, 1, 2, 2, 1, 0][f] * 0.8
    sides = (-1, 1)
    for k in sides:  # bon chan khop moi ben
        for i in range(4):
            a = ph(f, (i + (k > 0)) % 2)
            up = max(0, math.sin(a)) * 2.2
            if d == 'S':
                x0, x1 = 24 + k * 3 + i * 1.6 - 2, 24 + k * (9 + i) + i * 2.2 - 3 + math.cos(a) * 1.6
            else:
                x0, x1 = 24 + k * 8, 24 + k * (15 + i * 1.3) + math.cos(a)
            y0 = 26 + i * 2.2 + bob
            kx, ky = (x0 + x1) / 2 + k * 2, y0 - 4 - up + i
            c.cap(x0, y0, kx, ky, 1.9, 1.5, CRAB, sep=K, amb=-0.15)
            c.cap(kx, ky, x1, 35 + i * 1.6 - up, 1.5, 0.6, CRAB, sep=K, amb=-0.1)
    y = 27 + bob
    if d == 'S':
        c.ell(25, y, 9, 7.6, CRAB, sep=K, ang=-8)
        c.ell(23, y - 2.6, 6, 3.6, ['b55945', 'eb9661', 'fdd179', 'fee1b8'], sep=None)
        for x in (15, 19):
            c.cap(x + 1, y - 4, x, y - 9, 1, 1, CRAB, sep=K)
            c.ell(x, y - 10, 1.4, 1.4, ['de9f47'] * 4, sep=K)
            c.px([(x - 1, y - 10)], K)
        claw(c, 13, y + 5, -1, op)
    else:
        c.ell(24, y, 11.6, 8, CRAB, sep=K)
        c.ell(24, y - 2.6, 8.4, 4.4, ['b55945', 'eb9661', 'fdd179', 'fee1b8'], sep=None)
        for x, yy in ((18, -1), (30, -1), (24, 3), (21, -4), (27, -4)):
            c.px([(x, y + yy), (x + 1, y + yy)], '5a1f33')
        if d == 'D':
            for k in sides:
                c.cap(24 + k * 4, y - 5, 24 + k * 5, y - 10, 1.1, 1, CRAB, sep=K)
                c.ell(24 + k * 5, y - 11, 1.5, 1.5, ['de9f47'] * 4, sep=K)
                c.px([(24 + k * 5, y - 11)], K)
            c.line(21, y + 5, 27, y + 5, '5a1f33')
            claw(c, 24 - 10, y + 9, 1, op)
            claw(c, 24 + 10, y + 9, -1, op)
        else:
            claw(c, 24 - 13, y - 9, 1, op)
            claw(c, 24 + 13, y - 9, -1, op)
            c.ell(24, y, 11.6, 8, CRAB, sep=K)
            c.line(18, y + 1, 30, y + 1, '5a1f33')
            for x, yy in ((19, -3), (29, -3), (24, -5), (24, 4)):
                c.px([(x, y + yy), (x + 1, y + yy)], 'eb9661')
    return c.outline()


# ---------------------------------------------------------------- RUA NUI LUA: mai go gai nhon, ke nut do ruc
def peak(c, x, y, w, h):
    c.poly([(x - w, y + h * 0.5), (x - w * 0.55, y - h * 0.3), (x, y - h), (x + w * 0.55, y - h * 0.3), (x + w, y + h * 0.5)],
           SHELL, 4, sep=K)
    c.line(x, y - h + 1, x, y + h * 0.4, '87857c', only=True)


def crack(c, pts, f):
    hot = ['df3532', 'eb9661', 'fdd179'][f % 3]
    for (x0, y0), (x1, y1) in zip(pts, pts[1:]):
        c.line(x0, y0 + 1, x1, y1 + 1, 'b22d2d', only=True)
        c.line(x0, y0, x1, y1, hot, only=True)


def turtle(f, d):
    c = C(96)
    s = math.sin(ph(f))
    bob = [0, -1, -2, 0, -1, -2][f]

    def foot(x, y, i, r=8):
        dx, up = step(f, i, 4)
        c.cap(x, y, x + dx, 82 - up, r, r * 0.8, SKIN, sep=K)
        for t in (-4, 0, 4):
            c.px([(x + dx + t, 85 - up + r * 0.4), (x + dx + t, 86 - up + r * 0.4)], 'fee1b8')

    y = 48 + bob
    if d == 'S':
        foot(40, 60, 1, 7)
        foot(72, 60, 0, 7)
        c.cap(80, 62, 93, 70 + s * 2, 5, 1.4, SKIN, sep=K)  # duoi
        c.cap(28, 58, 13, 50 + s, 8, 8, SKIN, sep=K)  # co
        c.ell(12, 48 + s, 10, 8, SKIN, sep=K)
        c.cap(4, 50 + s, 1, 51 + s, 2, 1.2, SKIN, sep=K)
        c.px([(9, 45), (10, 45), (9, 46), (10, 46)], 'fdd179')
        c.px([(9, 46)], K)
        c.line(3, 53, 14, 54, K)
        c.ell(55, y + 6, 32, 24, SHELL, sep=K, clip=lambda X, Y: Y < y + 16)
        for x, yy, w, h in ((34, y - 6, 9, 11), (50, y - 14, 11, 14), (68, y - 9, 10, 13), (82, y + 2, 7, 10)):
            peak(c, x, yy, w, h)
        crack(c, [(27, y + 6), (38, y + 2), (43, y + 9), (56, y + 1), (64, y + 8), (78, y + 6), (84, y + 12)], f)
        crack(c, [(43, y + 9), (40, y + 15)], f + 1)
        crack(c, [(64, y + 8), (68, y + 15)], f + 2)
        crack(c, [(56, y + 1), (52, y - 8)], f + 1)
        c.cap(24, y + 17, 84, y + 17, 3.4, 3.4, ['3d3333', '593e47', '734c44', 'a57855'], sep=K)  # vien mai
        foot(32, 64, 0)
        foot(70, 64, 1)
    else:
        for k, i in ((-1, 0), (1, 1)):
            foot(48 + k * 24, 56, i + 1, 7)
        if d == 'U':
            c.ell(48, y - 26, 8, 7, SKIN, sep=K)
        c.ell(48, y + 6, 32, 27, SHELL, sep=K, clip=lambda X, Y: Y < y + 20)
        for x, yy, w, h in ((48, y - 14, 10, 13), (29, y - 4, 8, 11), (67, y - 4, 8, 11), (38, y + 7, 9, 11),
                            (58, y + 7, 9, 11)):
            peak(c, x, yy, w, h)
        crack(c, [(20, y + 6), (32, y + 10), (40, y - 2), (48, y + 2), (56, y - 2), (66, y + 10), (76, y + 6)], f)
        crack(c, [(48, y + 2), (48, y + 18)], f + 1)
        crack(c, [(40, y - 2), (37, y - 12)], f + 2)
        crack(c, [(56, y - 2), (60, y - 13)], f)
        c.cap(21, y + 19, 75, y + 19, 3.4, 3.4, ['3d3333', '593e47', '734c44', 'a57855'], sep=K)
        for k, i in ((-1, 0), (1, 1)):
            foot(48 + k * 27, 66, i)
        if d == 'D':
            c.ell(48, y + 24 + s, 13, 11, SKIN, sep=K)
            c.ell(48, y + 31 + s, 8, 5, SKIN, sep=None)
            for k in (-1, 1):
                c.ell(48 + k * 7, y + 21 + s, 3, 3, ['b55945', 'de9f47', 'fdd179', 'fee1b8'], sep=K)
                c.px([(48 + k * 7, y + 21 + s), (48 + k * 7, y + 22 + s)], K)
            c.line(40, y + 31, 48, y + 33, K)
            c.line(48, y + 33, 56, y + 31, K)
            c.px([(45, y + 27), (51, y + 27)], K)
        else:
            c.cap(48, y + 20, 48 + s * 3, 80, 4, 1.4, SKIN, sep=K)
    return c.outline()


ALL = dict(croc=croc, leech=leech, leechlet=leechlet, toad=toad, lizard=lizard, crab=crab, turtle=turtle)
CH.update(
    croc=[(HIDE, 3), (HIDE, 2.2), (BELLY, 2), (HIDE, 1.6), (HIDE, 1.4)],
    leech=[(LEECH, 3), (LEECH, 2.2), (CRAB, 1.6), (LEECH, 1.6)],
    leechlet=[(LEECH, 2), (LEECH, 1.4), (LEECH, 1.2)],
    toad=[(TOAD, 6), (TOAD, 5), (BELLY, 4), (TOAD, 3.6), (BELLY, 3)],
    lizard=[(IGUANA, 2.6), (IGUANA, 2), (CRAB, 1.6), (IGUANA, 1.4)],
    crab=[(CRAB, 3), (CRAB, 2.2), (CRAB, 1.6), (CRAB, 1.4), (BELLY, 1.4)],
    turtle=[(SHELL, 6), (SHELL, 5), (SKIN, 4), (SHELL, 4), (CRAB, 3), (SKIN, 3)],
)


def main():
    for n, fn in ALL.items():
        for d in 'DUS':
            fr = [fn(f, d).img() for f in range(6)]
            strip(fr).save(f'{OUT}/{d}_{n}_Walk.png')
            strip(death(n, fr[0], d)).save(f'{OUT}/{d}_{n}_Death.png')


def sheet(path, z=3):
    o = Image.new('RGBA', (96 * z * 6, 96 * z * len(ALL)), (146, 140, 110, 255))
    for j, n in enumerate(ALL):
        for i, (d, fr) in enumerate((('D', 0), ('U', 0), ('S', 0), ('S', 3), ('D', 3), ('S', 2))):
            im = Image.open(f'{OUT}/{d}_{n}_{"Death" if i == 5 else "Walk"}.png').convert('RGBA')
            w = im.height
            q = im.crop((fr * w, 0, fr * w + w, w))
            q = q.resize((w * z * (96 // w if w == 96 else 1), w * z), 0) if w == 96 else q.resize((48 * z * 2, 48 * z * 2), 0)
            o.alpha_composite(q.resize((96 * z, 96 * z), 0), (i * 96 * z, j * 96 * z))
    o.save(path)


if __name__ == '__main__':
    import random  # noqa: F401  (pix da import)

    main()
    if len(sys.argv) > 1:
        sheet(sys.argv[1])
