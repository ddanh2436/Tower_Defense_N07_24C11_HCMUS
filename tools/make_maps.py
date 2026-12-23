"""Ve nen map 960x540 (game phong x2) + ghi Tower/data/map5.txt, map6.txt (luoi, diem re, nguon sang)."""

import math
import random

from pix import *

T = 30
W, H = 960, 540


def noise(w, h, cell, seed):
    r = np.random.RandomState(seed).rand(h // cell + 3, w // cell + 3)
    y, x = np.mgrid[0:h, 0:w] / cell
    i, j = y.astype(int), x.astype(int)
    u, v = y - i, x - j
    u, v = u * u * (3 - 2 * u), v * v * (3 - 2 * v)
    return (r[i, j] * (1 - u) + r[i + 1, j] * u) * (1 - v) + (r[i, j + 1] * (1 - u) + r[i + 1, j + 1] * u) * v


def pathdist(pts):
    yy, xx = np.mgrid[0:H, 0:W].astype(float)
    d = np.full((H, W), 1e9)
    for (r0, c0), (r1, c1) in zip(pts, pts[1:]):  # khoang cach chebyshev: goc vuong giong map goc
        x0, x1 = sorted(((c0 + 0.5) * T, (c1 + 0.5) * T))
        y0, y1 = sorted(((r0 + 0.5) * T, (r1 + 0.5) * T))
        dx = np.maximum(np.maximum(x0 - xx, xx - x1), 0)
        dy = np.maximum(np.maximum(y0 - yy, yy - y1), 0)
        d = np.minimum(d, (dx**6 + dy**6) ** (1 / 6))
    return d


def cobble(ramp, seed, cell=11):
    rs = np.random.RandomState(seed)
    gy, gx = H // cell + 3, W // cell + 3
    py = (np.arange(gy)[:, None] - 1 + rs.rand(gy, gx) * 0.85) * cell
    px = (np.arange(gx)[None] - 1 + rs.rand(gy, gx) * 0.85) * cell
    tone = rs.rand(gy, gx)
    yy, xx = np.mgrid[0:H, 0:W]
    d1 = np.full((H, W), 1e9)
    d2 = d1.copy()
    t = np.zeros((H, W))
    ox = d1 * 0
    oy = d1 * 0
    for a in range(-2, 3):
        for b in range(-2, 3):
            i, j = np.clip(yy // cell + 1 + a, 0, gy - 1), np.clip(xx // cell + 1 + b, 0, gx - 1)
            dx, dy = xx - px[i, j], (yy - py[i, j]) * 1.15
            d = np.hypot(dx, dy)
            c = d < d1
            d2 = np.where(c, d1, np.minimum(d2, d))
            t = np.where(c, tone[i, j], t)
            ox = np.where(c, dx, ox)
            oy = np.where(c, dy, oy)
            d1 = np.where(c, d, d1)
    e = d2 - d1
    idx = np.where(t > 0.62, 3, 2)
    idx = np.where((e < 3.6) & (ox + oy > 0), 1, idx)
    idx = np.where((e < 3.4) & (ox + oy < -3), 4, idx)
    idx = np.where(e < 1.5, 0, idx)
    return np.array([rgb(c) for c in ramp], np.uint8)[idx]


def tree(ramp, seed, trunk='wood', r0=22):
    c = C(76, 88)
    r = random.Random(seed)
    x, y = 38, 34
    for dx, dy in ((-9, 1), (-3, 5), (4, 4), (10, 0)):
        c.cap(x + dx * 0.35, 62, x + dx, 78 + dy * 0.6, 4.2, 2.2, trunk, sep='3d3333')
    c.cap(x, 50, x, 72, 6, 6.6, trunk, sep=None)
    bl = sorted(
        [
            (x + math.cos(a) * q * r0 * 1.06, y + math.sin(a) * q * r0 * 0.9, r.uniform(7, 10))
            for a, q in [(i * 2 * math.pi / 11 + r.uniform(-0.2, 0.2), 0.82) for i in range(11)]
            + [(i * 2 * math.pi / 5 + 0.4, 0.42) for i in range(5)]
        ],
        key=lambda b: -b[1],
    )
    c.ell(x, y + 2, r0 * 1.1, r0 * 0.98, [ramp[0]] * 4, sep=None)
    for bx, by, br in bl:
        am = ((y - by) * 0.55 + (x - bx) * 0.35) / r0 * 0.75 - 0.12
        c.ell(bx, by, br, br * 0.88, ramp, sep=ramp[0], amb=am)
    c.ell(x - 5, y - 6, 9, 7.4, ramp, sep=ramp[0], amb=0.14)
    m = np.argwhere(c.a[:56, :, 3] > 0)
    for _ in range(130):  # vay la
        yy, xx = m[r.randrange(len(m))]
        col = tuple(c.a[yy, xx, :3])
        k = [i for i, q in enumerate(ramp) if rgb(q) == col]
        if k:
            q = ramp[min(len(ramp) - 1, k[0] + 1)] if r.random() < 0.5 else ramp[max(0, k[0] - 1)]
            c.line(xx, yy, xx + 1, yy, q, only=True)
            c.line(xx - 1, yy + 1, xx - 1, yy + 1, q, only=True)
    return c.outline().img()


def pine(seed, snow=True):
    c = C(60, 92)
    G = ['16304a', '1f4a5c', '2f6a6b', '4d8f7c']
    r = random.Random(seed)
    c.cap(30, 74, 30, 86, 4.4, 5, 'dwood', sep=None)
    for i in range(5):
        y = 78 - i * 14
        w = 25 - i * 4.4
        n = 7 - i
        pts = (
            [(30, y - 25), (30 - w * 0.45, y - 12)]
            + [
                (30 - w + 2 * w * k / (2 * n) * 1.0, y + (3 if k % 2 == 0 else -1) + r.uniform(-0.6, 0.6))
                for k in range(2 * n + 1)
            ]
            + [(30 + w * 0.45, y - 12)]
        )
        c.poly(pts, G, 5, sep='0c1f33')
        if snow:
            c.poly(
                [
                    (30, y - 25),
                    (30 - w * 0.42, y - 12),
                    (30 - w * 0.8, y - 2),
                    (30 - w * 0.55, y - 5),
                    (30 - w * 0.38, y - 1),
                    (30 - w * 0.12, y - 6),
                    (30 + w * 0.1, y - 2),
                    (30 + w * 0.3, y - 7),
                    (30 + w * 0.36, y - 13),
                ],
                ['8fa8d0', 'b4c8e4', 'dce8f7', 'ffffff'],
                3,
                sep=None,
            )
    return c.outline().img()


def rock(seed, st, top=None, s=1.0):
    c = C(48, 40)
    r = random.Random(seed)
    n = 8
    pts = [
        (
            24 + math.cos(i * 2 * math.pi / n) * 16 * s * r.uniform(0.82, 1.08),
            24 + math.sin(i * 2 * math.pi / n) * 11 * s * r.uniform(0.85, 1.1),
        )
        for i in range(n)
    ]
    c.poly(pts, st, 7, sep=None)
    c.line(24, 18, 28, 27, st[0], only=True)
    c.line(28, 27, 24, 32, st[0], only=True)
    if top:
        c.ell(21, 24 - 9 * s, 10 * s, 3.4 * s, top, sep=None)
        c.ell(29, 24 - 7 * s, 6 * s, 2.6 * s, top, sep=None)
    return c.outline().img()


def lampost(snow=False):
    c = C(30, 60)
    c.cap(15, 56, 15, 16, 1.6, 1.4, 'dwood', sep=None)
    c.cap(15, 17, 24, 13, 1.3, 1.0, 'dwood', sep=None)
    c.line(23, 14, 23, 19, 'de9f47')
    c.poly([(19, 20), (27, 20), (28, 29), (18, 29)], ['de9f47', 'fdd179', 'fff3cf', 'ffffff'], 2, sep=K, amb=0.3)
    c.poly([(18, 20), (23, 16), (28, 20)], 'red', 2, sep=K)
    c.line(18, 30, 28, 30, 'b55945')
    c.ell(15, 56, 5, 2.4, 'dstone', sep=None)
    return c.outline().img()


def shrooms(seed, ramp):
    c = C(34, 30)
    r = random.Random(seed)
    for x, y, s in ((9, 20, 4.4), (24, 22, 4), (16, 15, 6.4)):
        c.cap(x, y, x, y + 6, 1.5, 1.8, ['6fa9b8', 'a4e2f4', 'f1fbff', 'f1fbff'], sep=None)
        c.ell(x, y, s, s * 0.8, ramp, sep=K, clip=lambda X, Y: Y < y + 1.4)
        c.px([(x - 1, y - 2), (x + 2, y - 1)], 'f1fbff')
    return c.outline().img()


def fern(col):
    c = C(30, 24)
    for a in (-70, -42, -14, 14, 42, 70):
        t = math.radians(a)
        for i in range(12):
            x, y = 15 + math.sin(t) * i, 20 - math.cos(t) * i + i * i * 0.05 * abs(math.sin(t))
            c.px([(x, y)], col[1])
            if i > 2:
                c.px([(x - 1, y), (x + 1, y - 1)], col[2 if i % 2 else 0])
    return c.img()


def log():
    c = C(64, 34)
    c.cap(12, 22, 48, 16, 7.4, 7, 'wood', sep=None)
    c.ell(50, 16, 5, 7, ['734c44', 'a57855', 'bcad9f', 'fee1b8'], sep=K)
    for r in (3.4, 1.6):
        c.px([(50 + math.cos(t / 8) * r * 0.8, 16 + math.sin(t / 8) * r * 1.2) for t in range(51)], '734c44')
    c.ell(22, 14, 8, 3, 'moss', sep=None)
    c.ell(33, 12, 5, 2.4, 'moss', sep=None)
    c.cap(30, 14, 33, 5, 2, 1.2, 'wood', sep=K)
    return c.outline().img()


def pillar(seed, st, h=40):
    c = C(34, 64)
    y = 54 - h
    c.poly([(9, y + 3), (14, y), (18, y + 4), (24, y + 1), (24, 54), (9, 54)], st, 5, sep=None)
    for yy in range(y + 9, 54, 9):
        c.line(9, yy, 24, yy, st[0], only=True)
        c.line(9, yy + 1, 24, yy + 1, st[3], only=True)
    c.poly([(5, 52), (28, 52), (30, 59), (3, 59)], st, 3, sep=K)
    c.ell(12, 57, 6, 2.4, 'moss', sep=None)
    return c.outline().img()


def belltower(snow=False):
    """dich: thap chuong dong tren gian go do, 100x130"""
    c = C(104, 132)
    st = ['405273', '6c81a1', '94a3bb', 'bbc3d0']
    br = ['7a4a22', 'b9782f', 'e8b04a', 'fff0b8']
    c.poly([(10, 108), (94, 108), (100, 124), (4, 124)], st, 5, sep=None)
    for x in range(12, 98, 14):
        c.line(x, 110, x - 1, 122, st[0], only=True)
    c.line(6, 116, 98, 116, st[0], only=True)
    c.line(6, 117, 98, 117, st[3], only=True)
    for k in (-1, 1):
        c.cap(52 + k * 34, 106, 52 + k * 28, 34, 4.6, 4, 'red', sep=K)
        c.poly(
            [(52 + k * 34 - 6, 102), (52 + k * 34 + 6, 102), (52 + k * 34 + 7, 110), (52 + k * 34 - 7, 110)],
            'dstone',
            2,
            sep=K,
        )
    c.cap(18, 92, 86, 92, 2.6, 2.6, 'red', sep=K)
    c.cap(20, 44, 84, 44, 3.4, 3.4, 'red', sep=K)
    c.cap(52, 40, 52, 52, 2, 2, 'dwood', sep=K)
    c.poly(
        [(47, 50), (57, 50), (66, 58), (69, 74), (74, 86), (30, 86), (35, 74), (38, 58)],
        br,
        9,
        sep=K,
        th=[-0.02, 0.42, 0.86],
    )
    c.line(37, 62, 67, 62, br[0], only=True)
    c.line(36, 63, 68, 63, br[3], only=True)
    c.line(34, 77, 71, 77, br[0], only=True)
    c.line(30, 85, 74, 85, br[0], only=True)
    c.line(31, 83, 73, 83, br[3], only=True)
    for x in (43, 52, 61):
        c.poly([(x - 2, 70), (x, 66), (x + 2, 70), (x, 74)], br, 1, sep=br[0])
    c.ell(52, 89, 4, 4, 'dstone', sep=K)
    rf = ['3a2a4b', '5a3d6b', '7d5a8c', 'b08fbf'] if not snow else ['405273', '8fa8d0', 'dce8f7', 'ffffff']
    c.poly([(52, 4), (62, 18), (96, 34), (99, 41), (52, 34), (5, 41), (8, 34), (42, 18)], rf, 5, sep=K)
    for i in range(6):
        c.line(52 + (i - 2.5) * 3, 14, 52 + (i - 2.5) * 16, 36, rf[0], only=True)
    c.ell(52, 5, 3.4, 4, 'gold', sep=K)
    for k in (-1, 1):
        c.line(52 + k * 44, 40, 52 + k * 44, 46, 'de9f47')
        c.poly(
            [(52 + k * 44 - 3, 46), (52 + k * 44 + 3, 46), (52 + k * 44 + 4, 54), (52 + k * 44 - 4, 54)],
            ['de9f47', 'fdd179', 'fff3cf', 'ffffff'],
            2,
            sep=K,
            amb=0.3,
        )
    return c.outline().img()


def gate(st, glow):
    c = C(70, 110)
    c.poly([(6, 104), (6, 30), (18, 12), (40, 8), (58, 22), (64, 40), (64, 104)], st, 7, sep=None)
    for y in range(20, 104, 12):
        c.line(6, y, 64, y, st[0], only=True)
        for x in range(8 + y // 12 % 2 * 6, 64 + y // 12 % 2 * 6, 13):
            c.line(x, y, x, y + 11, st[0], only=True)
    c.poly(
        [(16, 104), (16, 46), (24, 32), (36, 28), (48, 36), (54, 50), (54, 104)],
        ['0c0f2a', '151a3c', glow[0], glow[1]],
        9,
        sep=K,
        th=[0.5, 0.9, 1.2],
    )
    c.ell(35, 66, 5, 5, ['5a1f33', 'df3532', 'eb9661', 'fee1b8'], sep=None)
    c.ell(35, 66, 1.4, 4, [K] * 4, sep=None)
    return c.outline().img()


def house(seed):
    c = C(84, 90)
    st = ['405273', '6c81a1', '94a3bb', 'bbc3d0']
    c.poly([(14, 44), (70, 44), (70, 82), (14, 82)], ['4a3a3a', '6b5048', '8a6a5c', 'b08a72'], 3, sep=None)
    for x in (14, 32, 52, 69):
        c.line(x, 44, x, 82, '3d3333')
    c.line(14, 63, 70, 63, '3d3333')
    c.poly([(14, 78), (70, 78), (72, 84), (12, 84)], st, 2, sep=K)
    for x, y in ((18, 50), (56, 50), (18, 67)):
        c.flat([(x, y), (x + 10, y), (x + 10, y + 9), (x, y + 9)], 'fdd179', sep=K)
        c.line(x + 5, y, x + 5, y + 9, 'b55945')
        c.line(x, y + 4, x + 10, y + 4, 'b55945')
        c.line(x, y, x + 10, y, 'fff3cf')
    c.poly([(37, 66), (47, 66), (47, 83), (37, 83)], 'wood', 2, sep=K)
    c.poly([(56, 6), (64, 6), (64, 26), (56, 26)], st, 2, sep=K)
    c.poly([(42, 6), (78, 42), (74, 48), (10, 48), (6, 42)], ['8fa8d0', 'b4c8e4', 'dce8f7', 'ffffff'], 7, sep=K)
    for x in range(12, 76, 7):
        c.poly([(x, 46), (x + 4, 46), (x + 2, 52 + (x * 7) % 5)], ICEL, 1, sep=None)
    return c.outline().img()


ICEL = ['5aa0dc', 'a4e2f4', 'f1fbff', 'ffffff']
TH = {
    'MAP_5': dict(
        file='map5',
        name='mist',
        seed=11,
        wp=[(12.5, -1.5), (12.5, 7.5), (4.5, 7.5), (4.5, 15.5), (12.5, 15.5), (12.5, 23.5), (4.5, 23.5), (4.5, 32.5)],
        ground=['26433f', '305249', '3b6353', '48765c', '5a8a63'],
        path=['4a3547', '7d5a66', 'a87f7c', 'bf9a8c', 'e0bfa2'],
        edge=['2b3b3a', '5a8a63'],
        ambient='6f78b4',
        fog='9fb4d8 46',
        leaf='red',
    ),
    'MAP_6': dict(
        file='map6',
        name='snow',
        seed=23,
        wp=[(8.5, -1.5), (8.5, 8.5), (3.5, 8.5), (3.5, 23.5), (13.5, 23.5), (13.5, 14.5), (8.5, 14.5), (8.5, 32.5)],
        ground=['7f97c4', '93acd3', 'a9c0e0', 'c3d6ec', 'e2edf8'],
        path=['34394f', '535d78', '6f7b95', '8893aa', 'aeb9cb'],
        edge=['5f76a6', 'f6fbff'],
        ambient='5f6cae',
        fog='c8dcff 30',
        leaf='snow',
    ),
}


def make(mid):
    t = TH[mid]
    r = random.Random(t['seed'])
    snow = t['leaf'] == 'snow'
    d = pathdist(t['wp'])
    n = noise(W, H, 46, t['seed']) * 0.55 + noise(W, H, 17, t['seed'] + 1) * 0.3 + noise(W, H, 5, t['seed'] + 2) * 0.15
    g = np.array([rgb(c) for c in t['ground']], np.uint8)[np.clip(((n - 0.28) / 0.44 * 5).astype(int), 0, 4)]
    wob = (noise(W, H, 6, 91) - 0.5) * 7 + (noise(W, H, 3, 92) - 0.5) * 3
    e = d + wob
    road = e < 29.5
    a = np.zeros((H, W, 4), np.uint8)
    a[..., 3] = 255
    a[..., :3] = g
    a[(e >= 29.5) & (e < 31.5), :3] = rgb(t['edge'][0])
    a[road, :3] = cobble(t['path'], t['seed'])[road]
    hl = (e >= 31.5) & (e < 33.5) & (noise(W, H, 4, 5) > 0.45)
    a[hl, :3] = rgb(t['edge'][1])
    gro = road & (e > 24) & (noise(W, H, 5, 77) > 0.6)
    a[gro, :3] = np.array([rgb(c) for c in t['ground']], np.uint8)[1 if not snow else 3]
    im = Image.fromarray(a, 'RGBA')
    c = C(W, H)
    c.a = np.array(im)
    onroad = lambda x, y: e[min(H - 1, max(0, int(y))), min(W - 1, max(0, int(x)))] < 33
    for _ in range(1500):  # chi tiet nen
        x, y = r.randrange(W), r.randrange(H)
        if onroad(x, y):
            if r.random() < 0.5:
                c.px(
                    [(x, y), (x + 1, y)] if not snow else [(x, y)],
                    r.choice(['c9413c', 'eb7a52', 'de9f47']) if not snow else 'dce8f7',
                )
            continue
        q = r.random()
        if not snow:
            if q < 0.45:
                c.px(
                    [(x, y), (x, y - 1), (x + 2, y), (x + 2, y - 1), (x + 2, y - 2), (x + 4, y)],
                    r.choice(['6fa071', '2b4a43', '7fb07a']),
                )
            elif q < 0.9:
                k = r.choice(['c9413c', 'eb7a52', '8f2a3a', 'de9f47'])
                c.px([(x, y), (x + 1, y), (x, y + 1)], k)
                c.px([(x + 1, y + 1)], '26433f')
            else:
                c.px([(x, y)], 'f1fbff')
                c.px([(x - 1, y), (x + 1, y), (x, y - 1), (x, y + 1)], 'a4a8e0')
        elif q < 0.5:
            c.line(x, y, x + r.randint(3, 9), y, r.choice(['f6fbff', '7f97c4']))
        elif q < 0.6:
            c.px([(x, y), (x, y - 1), (x, y - 2), (x + 2, y), (x + 3, y - 1)], '405273')
        else:
            c.px([(x, y)], 'ffffff')
    grid = [[0] * 32 for _ in range(18)]
    for i in range(18):
        for j in range(32):
            if d[i * T + 15, j * T + 15] < 30:
                grid[i][j] = 1
    if grid[0]:
        pass
    near = lambda i, j: d[min(H - 1, max(0, i * T + 15)), min(W - 1, max(0, j * T + 15))]
    items, lights = [], []

    def block(i0, j0, i1, j1):
        for i in range(max(0, i0), min(18, i1 + 1)):
            for j in range(max(0, j0), min(32, j1 + 1)):
                if grid[i][j] == 0:
                    grid[i][j] = 64

    def free(i0, j0, i1, j1, m=46):
        return all(
            0 <= i < 18 and 0 <= j < 32 and grid[i][j] == 0 and near(i, j) > m
            for i in range(i0, i1 + 1)
            for j in range(j0, j1 + 1)
        )

    def add(im, cx, by, sh=1.0):
        items.append((by, im, cx, sh))

    reds = [
        ['5a1f33', '8f2a3a', 'c9413c', 'eb7a52', 'fdb06a'],
        ['6b2a2a', 'a8432f', 'dc7a3a', 'f0ad4e', 'fbe08a'],
        ['4a1c3d', '7a2650', 'b03a62', 'dd6a7c', 'f5a99a'],
    ]
    big = [tree(reds[i % 3], 40 + i, r0=20 + i % 3 * 2) for i in range(6)] if not snow else [pine(i) for i in range(5)]
    # moc: cong vao, thap chuong o loi ra
    er, ec = t['wp'][0][0], t['wp'][-1][0]
    add(gate(['303843', '4c5a72', '6c81a1', '94a3bb'], ['2c2f5a', '4a3f7a']), 12, int((er + 0.5) * T) + 44, 0)
    block(int(er) - 1, 0, int(er) - 1, 0)
    bx, by = 30.0 * T + 8, int((ec - 1) * T) + 8
    add(belltower(snow), bx, by)
    block(int(ec) - 4, 28, int(ec) - 1, 31)
    lights += [(bx, by - 46, 150, 'ffc870'), (bx - 44, by - 78, 60, 'ffd890'), (bx + 44, by - 78, 60, 'ffd890')]
    lights.append((12, int((er + 0.5) * T) + 6, 90, 'ff5a6a'))
    for i0, j0, i1, j1 in ((0, 0, 2, 4), (0, 28, 0, 31), (16, 0, 17, 31)):  # duoi HUD: ram cay
        for i in range(i0, i1 + 1):
            for j in range(j0, j1 + 1):
                if grid[i][j] == 0 and near(i, j) > 34:
                    if (i + j) % 2 == 0:
                        add(r.choice(big), j * T + 15 + r.randint(-6, 6), (i + 1) * T + r.randint(0, 8))
                    grid[i][j] = 64
    if snow:
        for i, j in ((11, 5), (11, 28), (6, 12)):
            if free(i - 1, j - 1, i, j + 1, 40):
                add(house(i), j * T + 15, (i + 1) * T - 2)
                block(i - 2, j - 1, i, j + 1)
                lights += [(j * T - 6, i * T - 6, 70, 'ffca70'), (j * T + 32, i * T - 6, 60, 'ffca70')]
    else:
        px, py = 11.5 * T, 11.6 * T  # ho nuoc nho
        yy, xx = np.mgrid[0:H, 0:W]
        q = np.hypot((xx - px) / 50, (yy - py) / 30) + (noise(W, H, 12, 3) - 0.5) * 0.35
        for lim, col in ((1.12, '26433f'), (1.03, '7a8a6a'), (0.96, '1f3a5c'), (0.84, '2d5a7d'), (0.55, '3f7d99')):
            m = q < lim
            c.a[m, :3] = rgb(col)
        for k in range(16):
            x, y = px + r.uniform(-34, 30), py + r.uniform(-18, 18)
            if q[int(y), int(x)] < 0.8:
                c.line(x, y, x + r.randint(3, 8), y, '8fd0dc')
        for x, y in ((px - 22, py + 8), (px + 20, py - 6), (px + 6, py + 13)):
            c.ell(x, y, 5, 3, 'green', sep='1f3a5c')
            c.px([(x + 1, y)], 'fdb0c0')
        block(10, 10, 12, 12)
        lights.append((px, py, 80, '5ac8ff'))
    cand = [(i, j) for i in range(18) for j in range(32)]
    r.shuffle(cand)
    for i, j in cand:  # cay lon 2x2 o xa duong
        if free(i - 1, j, i, min(31, j + 1), 62) and r.random() < 0.72:
            add(r.choice(big), (j + 1) * T + r.randint(-4, 4), (i + 1) * T - 1 + r.randint(-3, 2))
            block(i - 1, j, i, j + 1)
    st = ['303843', '636663', '87857c', 'bcad9f'] if not snow else ['405273', '6c81a1', '94a3bb', 'bbc3d0']
    top = 'moss' if not snow else ['b4c8e4', 'dce8f7', 'ffffff', 'ffffff']
    k = 0
    for i, j in cand:  # do nho 1 o
        if not free(i, j, i, j, 44) or r.random() > 0.36:
            continue
        q = k % 6
        k += 1
        x, y = j * T + 15, (i + 1) * T - 2
        if q == 0:
            add(lampost(), x, y, 0.5)
            lights.append((x + 8, y - 32, 105, 'ffc061'))
        elif q == 1:
            add(rock(k, st, top, r.uniform(0.8, 1.05)), x, y + 4)
        elif q == 2:
            if snow:
                add(rock(k + 5, ICEL, None, 0.8), x, y)
            else:
                add(shrooms(k, ['2b5a8c', '3f9ac0', '7fe0e8', 'd8fbff']), x, y)
                lights.append((x, y - 10, 60, '58d8ff'))
        elif q == 3:
            add(pillar(k, st, r.randint(24, 42)), x, y + 2)
        elif q == 4 and not snow:
            add(log(), x, y + 4)
        else:
            add(fern(['2b5a43', '4f9a5f', '8ccf7a']) if not snow else pine(k).resize((40, 61), 0), x, y)
        grid[i][j] = 64
    for i, j in cand:  # duong xi/co cao: khong chan o
        if grid[i][j] == 0 and near(i, j) > 34 and r.random() < 0.1 and not snow:
            add(fern(['2b4a43', '3f7a55', '6fae6c']), j * T + r.randint(6, 24), i * T + r.randint(14, 28), 0)
    base = c.img()
    shw = np.array(base).astype(float)
    yy, xx = np.mgrid[0:H, 0:W]
    for by, im, cx, sh in items:  # bong do nghieng phai
        if sh <= 0:
            continue
        w = im.getbbox()
        rr = (w[2] - w[0]) * 0.46 * sh + 3
        x0, x1, y0, y1 = [
            int(v)
            for v in (
                max(0, cx - rr - 6),
                min(W, cx + rr * 1.7 + 8),
                max(0, by - rr * 0.6 - 4),
                min(H, by + rr * 0.6 + 4),
            )
        ]
        if x1 <= x0 or y1 <= y0:
            continue
        s = np.hypot((xx[y0:y1, x0:x1] - cx - rr * 0.35) / (rr * 1.15), (yy[y0:y1, x0:x1] - by + 3) / (rr * 0.42))
        f = np.where(s < 0.82, 0.62, np.where((s < 1) & ((xx[y0:y1, x0:x1] + yy[y0:y1, x0:x1]) % 2 == 0), 0.7, 1.0))
        shw[y0:y1, x0:x1, :3] *= f[..., None]
    base = Image.fromarray(shw.astype(np.uint8), 'RGBA')
    for by, im, cx, sh in sorted(items, key=lambda q: q[0]):
        x, y = int(cx - im.width / 2), int(by - im.getbbox()[3])
        L = Image.new('RGBA', base.size)
        L.paste(im, (x, y))
        base.alpha_composite(L)
    base.convert('RGB').save(f"{OUT}/bg_{t['name']}.png")
    base.resize((480, 270), Image.BOX).convert('RGB').crop((96, 0, 384 + 32, 270)).save(f"{OUT}/thumb_{t['name']}.png")
    with open(f"{ROOT}/Tower/data/{t['file']}.txt", 'w', newline='\n') as f:
        f.write(f"[{mid}]\nlayout\n" + '\n'.join(' '.join(map(str, q)) for q in grid) + "\nendlayout\n")
        f.write(
            f"background assets/new/bg_{t['name']}.png\nambient {t['ambient']}\nfog {t['fog']}\n"
            + ''.join(f"waypoint {a} {b}\n" for a, b in t['wp'])
        )
        f.write(''.join(f"light {int(x*2)} {int(y*2)} {q*2} {col}\n" for x, y, q, col in lights) + f"[/{mid}]\n")
    print(
        mid,
        'o xay duoc',
        sum(v == 0 for q in grid for v in q),
        'den',
        len(lights),
        'px duong',
        sum(abs(a[0] - b[0]) + abs(a[1] - b[1]) for a, b in zip(t['wp'], t['wp'][1:])) * 60,
    )


if __name__ == '__main__':
    for m in TH:
        make(m)
