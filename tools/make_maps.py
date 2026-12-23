"""Ve nen map 960x540 (game phong x2).

MAP_5, MAP_6: ghi ca Tower/data/map5.txt, map6.txt (luoi, diem re, nguon sang).
MAP_2..4: luoi va duong da chot, chi ve lai canh. O bi chan doc tu tests/fixtures/luoi_map_cu.txt; map2..4.txt chi duoc
thay cac dong background/ambient/fog/soil/weather/light. Sau do chay `h.exe thumbs` de ve lai anh nho."""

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
        soil='4c6650',
        weather='leaves',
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
        soil='93a6ca',
        weather='snow',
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
            f"background assets/new/bg_{t['name']}.png\nambient {t['ambient']}\nfog {t['fog']}\nsoil {t['soil']}\n"
            + f"weather {t['weather']}\n"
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



# ============================================================ boi canh rieng cho MAP_2..4

ASSETS = ROOT + '/Tower/assets/'
LIT = ['de9f47', 'fdd179', 'fee1b8', 'fff3cf']


def asset(name, pal=None):
    """anh co san, doi mau theo bang {cu: moi}"""
    im = Image.open(f'{ASSETS}{name}.png').convert('RGBA')
    a = np.array(im)
    b = a.copy()
    for k, v in (pal or {}).items():
        b[(a[..., :3] == rgb(k)).all(-1) & (a[..., 3] > 0), :3] = rgb(v)
    return Image.fromarray(b, 'RGBA')


def leaves(*ramp):
    return dict(zip(('3c5c37', '5d8144', 'adb264'), ramp))


ROOF = dict(
    blue={},
    red={'6c81a1': 'b5563f', '405273': '7d3340', '303843': '52263a'},
    plum={'6c81a1': '8a6a92', '405273': '59436f', '303843': '3c2d52'},
    straw={'6c81a1': 'c9a25a', '405273': '94703f', '303843': '5f4632'},
)
# o cua so cua tung nha (x0, y0, x1, y1) va cac hang mai cat bot cho vua o dat
WIN = dict(
    House1=[(32, 76, 45, 91), (71, 76, 84, 91), (72, 45, 85, 61)],
    House2=[(70, 67, 85, 83), (104, 67, 119, 83), (125, 67, 140, 83), (30, 98, 45, 114), (70, 98, 85, 114)],
    House3=[(53, 78, 68, 94), (81, 78, 96, 94)],
    House4=[(89, 80, 103, 95), (108, 112, 123, 129)],
)


def lit_house(name, roof, cut=()):
    im = asset(name, ROOF[roof])
    a = np.array(im)
    lamps = []
    for x0, y0, x1, y1 in WIN[name]:
        w = a[y0:y1, x0:x1]
        pane = (w[..., :3] == rgb('3d3333')).all(-1)
        yy = np.arange(y1 - y0)[:, None] * 4 // (y1 - y0) + np.zeros(w.shape[:2], int)
        w[pane, :3] = np.array([rgb(c) for c in LIT[::-1]], np.uint8)[yy[pane]]
        w[(w[..., :3] == rgb('734c44')).all(-1), :3] = rgb('b55945')
        lamps.append(((x0 + x1) / 2, (y0 + y1) / 2 - sum(q1 - q0 for q0, q1 in cut if q1 <= y0)))
    keep = [y for y in range(a.shape[0]) if not any(q0 <= y < q1 for q0, q1 in cut)]
    return Image.fromarray(a[keep], 'RGBA'), lamps


def setts(ramp, seed, bw=13, bh=9):
    """da lat hang so le"""
    rs = np.random.RandomState(seed)
    yy, xx = np.mgrid[0:H, 0:W]
    i = yy // bh
    x = xx + (i % 2) * (bw // 2) + rs.randint(0, 3, H // bh + 1)[i]
    j = x // bw
    u, v = x % bw, yy % bh
    t = rs.rand(H // bh + 1, W // bw + 3)[i, j]
    idx = np.where(t > 0.6, 3, 2)
    idx = np.where((v == 1) | (u == 1), np.minimum(4, idx + 1), idx)
    idx = np.where((v == bh - 1) | (u == bw - 1), 1, idx)
    idx = np.where((v == 0) | (u == 0), 0, idx)
    idx = np.where((noise(W, H, 5, seed + 9) > 0.72) & (idx > 1), idx - 1, idx)
    return np.array([rgb(c) for c in ramp], np.uint8)[idx]


def barrel(top=None):
    c = C(22, 28)
    c.poly([(4, 7), (17, 7), (19, 14), (17, 24), (4, 24), (2, 14)], 'wood', 6, sep=None)
    for y in (10, 20):
        c.line(3, y, 18, y, '405273', only=True)
        c.line(3, y + 1, 18, y + 1, '6c81a1', only=True)
    c.ell(10.5, 7, 7, 3.2, top or ['3d3333', '734c44', 'a57855', 'a57855'], sep=K)
    return c.outline().img()


def flowerbed(seed, cols, wide=30, leaf='green'):
    c = C(wide, 26)
    r = random.Random(seed)
    c.poly([(1, 13), (wide - 3, 13), (wide - 3, 23), (1, 23)], 'stone', 2, sep=None)
    for x in range(7, wide - 3, 8):
        c.line(x, 17, x, 23, '636663', only=True)
    for x in range(5, wide - 4, 5):
        c.ell(x + r.uniform(-1, 1), 11 + r.uniform(-2, 2), 4.6, 4.2, leaf, sep=None)
    for _ in range(wide // 3):
        x, y = r.randint(3, wide - 6), r.randint(6, 14)
        q = r.choice(cols)
        c.px([(x, y), (x + 1, y), (x, y + 1), (x + 1, y + 1)], q)
        c.px([(x, y)], 'fff3cf')
    return c.outline().img()


def pumpkins(seed):
    c = C(32, 26)
    o = ['8a3a2a', 'c9592f', 'eb8a3c', 'fdc05c']
    r = random.Random(seed)
    for x, y, s in ((9, 16, 6.6), (22, 17, 7.4), (15, 11, 5.6)) if r.random() < 0.5 else ((21, 12, 6), (11, 16, 8)):
        c.ell(x, y, s, s * 0.82, o, sep=K)
        for k in (-0.45, 0.1, 0.6):
            c.line(x + k * s, y - s * 0.6, x + k * s * 1.2, y + s * 0.6, o[1], only=True)
        c.line(x, y - s * 0.8, x + 1, y - s - 1, '44702d')
    return c.outline().img()


def bench():
    c = C(32, 22)
    for x in (5, 25):
        c.cap(x, 12, x, 19, 1.4, 1.4, 'dstone', sep=None)
    c.poly([(2, 3), (29, 3), (29, 7), (2, 7)], 'wood', 1, sep=K)
    c.poly([(1, 10), (30, 10), (30, 14), (1, 14)], 'wood', 1, sep=K)
    return c.outline().img()


def haystack(seed, s=1.0):
    c = C(42, 42)
    g = ['7a5a34', 'a57f43', 'cfa954', 'ecd07a']
    c.ell(21, 27, 16 * s, 12 * s, g, sep=None)
    c.poly([(21, 27 - 23 * s), (21 + 15 * s, 28), (21 - 15 * s, 28)], g, 8, sep=None)
    r = random.Random(seed)
    for _ in range(70):
        x, y = r.uniform(5, 37), r.uniform(4, 38)
        k = (x - 21) * 0.12
        c.line(x, y, x + k, y + 3, r.choice([g[0], g[3], g[1]]), only=True)
    c.cap(21, 27 - 25 * s, 21, 27 - 18 * s, 1.3, 1.3, 'dwood', sep=K)
    return c.outline().img()


def scarecrow():
    c = C(38, 46)
    c.cap(19, 14, 19, 43, 1.4, 1.6, 'dwood', sep=None)
    c.cap(4, 20, 34, 20, 1.3, 1.3, 'dwood', sep=None)
    c.poly([(8, 17), (30, 17), (31, 23), (25, 23), (26, 34), (12, 34), (13, 23), (7, 23)],
           ['5a2b33', '8f3a3a', 'c25a45', 'e08a5c'], 3, sep=K)
    c.line(13, 28, 25, 28, '3d3333', only=True)
    c.ell(19, 12, 5, 5, 'cream', sep=K)
    c.px([(17, 12), (21, 12)], K)
    c.poly([(19, 1), (31, 9), (7, 9)], ['7a5a34', 'a57f43', 'cfa954', 'ecd07a'], 4, sep=K)
    return c.outline().img()


def buffalo():
    c = C(58, 40)
    g = ['2b2a38', '454355', '67627a', '8d87a0']
    for x in (15, 21, 36, 42):
        c.cap(x, 24, x, 35, 2.6, 2, g, sep=K)
    c.ell(28, 18, 18, 9.5, g, sep=K)
    c.cap(10, 15, 7, 25, 1.2, 0.8, g, sep=K)
    c.ell(47, 16, 7, 5.6, g, sep=K)
    c.ell(51, 19, 4, 3.2, ['454355', '67627a', 'a79fb4', 'c4bccd'], sep=None)
    c.cap(44, 11, 36, 5, 1.8, 0.8, 'cream', sep=K)
    c.cap(49, 11, 55, 4, 1.8, 0.8, 'cream', sep=K)
    c.px([(48, 15)], 'f1fbff')
    return c.outline().img()


def bamboo(seed):
    c = C(64, 88)
    r = random.Random(seed)
    g = ['2f5a3a', '4c8446', '7fb053', 'b9d870']
    for i in range(7):
        x = 22 + i * 3.4
        tx = x + (i - 3) * 5 + r.uniform(-2, 2)
        ty = r.uniform(8, 26)
        c.cap(x, 82, tx, ty, 1.9, 1.1, g, sep='1f3d33')
        for k in range(1, 8):
            f = k / 8
            c.px([(x + (tx - x) * f - 1, 82 + (ty - 82) * f), (x + (tx - x) * f, 82 + (ty - 82) * f)], g[0])
        for _ in range(9):
            f = r.uniform(0.35, 1)
            px, py = x + (tx - x) * f, 82 + (ty - 82) * f
            s = r.choice((-1, 1))
            c.poly([(px, py), (px + s * 6, py - 2), (px + s * 12, py + 3), (px + s * 5, py + 2)], g, 1, sep='1f3d33')
    c.ell(32, 82, 16, 4, ['2f4a3a', '3b5a42', '5a7b52', '6f8f5c'], sep=None)
    return c.outline().img()


def topiary(kind, seed=0):
    c = C(32, 46)
    g = ['17353a', '235248', '37745a', '5f9d72']
    c.poly([(9, 36), (22, 36), (20, 43), (11, 43)], ['5a3a4a', '8a5560', 'b57a74', 'd9a68c'], 2, sep=None)
    if kind == 0:
        for y, w in ((36, 11), (27, 8.6), (18, 6.2)):
            c.ell(15.5, y - 5, w, 6.4, g, sep=g[0])
    elif kind == 1:
        c.poly([(15.5, 2), (25, 35), (6, 35)], g, 7, sep=g[0])
    else:
        c.cap(15.5, 24, 15.5, 36, 1.4, 1.4, 'dwood', sep=None)
        c.ell(15.5, 15, 11, 10.5, g, sep=g[0])
    r = random.Random(seed)
    m = np.argwhere(c.a[:36, :, 3] > 0)
    for _ in range(40):
        y, x = m[r.randrange(len(m))]
        if tuple(c.a[y, x, :3]) in (rgb(g[1]), rgb(g[2])):
            c.px([(x, y)], r.choice((g[0], g[3], g[1])))
    return c.outline().img()


def urn():
    c = C(28, 44)
    st = ['4a5478', '7c86a8', 'a9b2cc', 'e2e6f2']
    c.poly([(7, 34), (20, 34), (22, 42), (5, 42)], st, 3, sep=None)
    c.poly([(11, 24), (16, 24), (17, 34), (10, 34)], st, 2, sep=K)
    c.poly([(5, 15), (22, 15), (18, 25), (9, 25)], st, 3, sep=K)
    for x, y in ((8, 12), (14, 10), (19, 12), (12, 14), (17, 14)):
        c.ell(x, y, 3.6, 3.2, ['235248', '37745a', '5f9d72', '8fc48e'], sep=None)
    for x, y in ((8, 11), (14, 8), (19, 11), (12, 13)):
        c.px([(x, y), (x + 1, y), (x, y + 1), (x + 1, y + 1)], 'e0587a')
        c.px([(x, y)], 'ffc0cc')
    return c.outline().img()


def statue():
    c = C(32, 58)
    st = ['4a5478', '7c86a8', 'a9b2cc', 'e2e6f2']
    c.poly([(6, 44), (25, 44), (27, 55), (4, 55)], st, 3, sep=None)
    c.line(6, 49, 25, 49, st[0], only=True)
    c.poly([(11, 22), (20, 22), (23, 44), (8, 44)], st, 4, sep=K)
    c.ell(15.5, 16, 4.4, 5, st, sep=K)
    c.poly([(11, 23), (3, 14), (2, 28), (9, 34)], st, 2, sep=K)
    c.poly([(20, 23), (28, 14), (29, 28), (22, 34)], st, 2, sep=K)
    c.cap(12, 28, 19, 31, 1.8, 1.6, st, sep=st[0])
    return c.outline().img()


def fountain():
    c = C(92, 76)
    st = ['4a5478', '7c86a8', 'a9b2cc', 'e2e6f2']
    wt = ['1f4a78', '2f6f9f', '58a8cc', 'a8e4f4']
    c.ell(46, 52, 43, 21, st, sep=None)
    c.ell(46, 49, 37, 16, ['1f4a78'] * 4, sep=st[0])
    c.ell(46, 51, 34, 13, wt, sep=None, th=[-0.2, 0.55, 0.96])
    c.poly([(41, 26), (51, 26), (53, 50), (39, 50)], st, 4, sep=K)
    c.ell(46, 27, 19, 8, st, sep=K)
    c.ell(46, 25, 15, 5, wt, sep=st[0])
    c.cap(46, 12, 46, 24, 2.4, 3.4, st, sep=K)
    for k in (-1, 1):
        for q in range(11):
            f = q / 10
            c.px([(46 + k * (2 + 13 * f), 9 - 7 * math.sin(f * 2.6) + 14 * f * f)], 'd8f6ff')
            c.px([(46 + k * (15 + 9 * f), 27 + 24 * f * f)], 'a8e4f4')
            c.px([(46 + k * (16 + 9 * f), 28 + 24 * f * f)], 'd8f6ff')
    for x, y, w in ((22, 53, 6), (60, 56, 8), (38, 59, 7), (66, 49, 5)):
        c.line(x, y, x + w, y, 'd8f6ff')
    return c.outline().img()


def ironfence(n):
    c = C(n * T + 2, 30)
    k = ['1a1e3c', '2f3560', '555d8c', '8f98c4']
    for x in range(4, n * T, 6):
        c.line(x, 8, x, 26, k[1])
        c.px([(x, 7), (x, 6)], k[3])
    for y in (11, 23):
        c.line(1, y, n * T, y, k[2])
        c.line(1, y + 1, n * T, y + 1, k[0])
    for x in range(1, n * T + 1, 2 * T):
        c.poly([(x, 4), (x + 4, 4), (x + 4, 28), (x, 28)], ['4a5478', '7c86a8', 'a9b2cc', 'e2e6f2'], 1, sep=None)
    return c.outline().img()


def hedge(cells, seed):
    """mot hang bui xen vuong; cells[k] = (o tren cung la bui, o duoi cung la bui)"""
    n = len(cells)
    c = C(n * T, 32)
    g = np.array([rgb(x) for x in ('17353a', '235248', '2f6853', '43835f', '69a878')], np.uint8)
    q = noise(n * T, 32, 4, seed) * 0.8 + np.random.RandomState(seed).rand(32, n * T) * 0.2
    top = np.clip((q * 5).astype(int), 1, 3)
    c.a[..., 3] = 255
    for k, (up, down) in enumerate(cells):
        x = slice(k * T, k * T + T)
        if not up:
            top[:2, x] = 4
        if not down:
            top[21:, x] = np.clip(top[21:, x] - 2, 0, 1)
            top[20, x] = 4
            top[31, x] = 0
        if k == 0:
            top[:20, x.start] = 4
        if k == n - 1:
            top[:, x.stop - 1] = 0
    c.a[..., :3] = g[top]
    return c.img()


class Scene:
    """Canh cua mot map cu: nen c, vat items, den lights, o da co vat used, mat na nuoc/ruong da ve paint."""

    def __init__(s, mid, t):
        s.t = t
        s.r = random.Random(t['seed'])
        txt = open(ROOT + '/tests/fixtures/luoi_map_cu.txt').read().split('\n')
        k = next(i for i, l in enumerate(txt) if l.startswith(mid + '/'))
        s.grid = txt[k + 1 : k + 19]
        s.d = np.minimum.reduce([pathdist(w) for w in t['wp']])
        s.items, s.lights, s.used = [], [], set()
        s.paint = np.zeros((H, W), bool)
        a = np.zeros((H, W, 4), np.uint8)
        a[..., 3] = 255
        s.c = C(W, H)
        s.c.a = a

    def x(s, i, j):
        return 0 <= i < 18 and 0 <= j < 32 and s.grid[i][j] == 'x'

    def cells(s, im, cx, by):
        """phan o ma hinh che khi dat chan tai (cx, by)"""
        a = np.array(im)[..., 3] > 0
        bb = im.getbbox()
        x0, y0 = int(cx - im.width / 2), int(by - bb[3])
        out = {}
        for i in range((y0 + bb[1]) // T, (y0 + bb[3] - 1) // T + 1):
            for j in range((x0 + bb[0]) // T, (x0 + bb[2] - 1) // T + 1):
                v = a[max(0, i * T - y0) : max(0, i * T + T - y0), max(0, j * T - x0) : max(0, j * T + T - x0)].sum()
                if v:
                    out[i, j] = v / 900
        return out

    def put(s, im, cx, by, sh=1.0, lamps=(), force=False):
        """Dat hinh neu moi o no che dang ke deu bi chan va chua co vat khac. Tra ve True khi dat duoc."""
        cl = s.cells(im, cx, by)
        base = (int(by) - 2) // T
        if not force:
            for (i, j), v in cl.items():
                if i < 0 or i > 17 or j < 0 or j > 31:
                    continue
                if v > 0.22 and not s.x(i, j) or v > 0.3 and (i, j) in s.used and i >= base - 1:
                    return False
        s.used |= {q for q, v in cl.items() if v > 0.22}
        s.items.append((by, im, cx, sh))
        x0, y0 = int(cx - im.width / 2), int(by - im.getbbox()[3])
        s.lights += [(x0 + a, y0 + b, r, col) for a, b, r, col in lamps]
        return True

    def tile(s, im, i, j, w=1, dx=0, dy=0, **k):
        return s.put(im, j * T + w * T / 2 + dx, (i + 1) * T - 1 + dy, **k)

    def scatter(s, pool, pick=None):
        """Rai hinh vao cac o chan con trong. pool: [(hinh, den)]; pick(i, j) = hinh thu truoc tien"""
        cand = [(i, j) for i in range(18) for j in range(32) if s.x(i, j)]
        s.r.shuffle(cand)
        k = 0
        for i, j in cand:
            if (i, j) in s.used:
                continue
            k = pick(i, j) if pick else k
            for q in range(len(pool)):  # hinh qua cao so voi o tren thi thu hinh ke
                im, lamps = pool[(k + q) % len(pool)]
                if s.tile(im, i, j, 1, s.r.randint(-2, 2), lamps=lamps):
                    break
            k += 1

    def finish(s, name):
        shw = np.zeros((H, W), bool)
        kx, ky, tone = s.t['shadow']
        for by, im, cx, sh in s.items:
            if sh <= 0:
                continue
            bb = im.getbbox()
            h = int((bb[3] - bb[1]) * sh)
            w = im.width + int(kx * h) + 2
            q = im.getchannel('A').transform(
                (w, int(h * ky) + 1), Image.AFFINE, (1, -kx / ky, 0, 0, -1 / ky, bb[3] - 1), Image.NEAREST
            )
            m = np.asarray(q) > 0
            x0, y0 = int(cx - im.width / 2), int(by) - 1
            X0, Y0 = max(0, x0), max(0, y0)
            X1, Y1 = min(W, x0 + m.shape[1]), min(H, y0 + m.shape[0])
            if X1 > X0 and Y1 > Y0:
                shw[Y0:Y1, X0:X1] |= m[Y0 - y0 : Y1 - y0, X0 - x0 : X1 - x0]
        a = s.c.a.astype(float)
        a[shw, :3] *= tone
        base = Image.fromarray(a.astype(np.uint8), 'RGBA')
        over = Image.new('RGBA', base.size)
        for by, im, cx, sh in sorted(s.items, key=lambda q: q[0]):
            over.paste(im, (int(cx - im.width / 2), int(by - im.getbbox()[3])), im)
        base.alpha_composite(over)
        base.convert('RGB').save(f'{OUT}/bg_{name}.png')
        # Nguoi choi phai doan dung: o chan thi co vat, o xay duoc thi trong. Tra ve cac o sai.
        occ = (np.asarray(over)[..., 3] > 0) | s.paint
        bad = []
        hud = ((0, 0, 6, 1), (7, 0, 28, 2), (29, 0, 31, 1), (0, 15, 5, 17), (11, 15, 20, 17), (26, 16, 31, 17))
        for i in range(18):
            for j in range(32):
                if any(x0 <= j <= x1 and y0 <= i <= y1 for x0, y0, x1, y1 in hud):
                    continue  # duoi HUD: canBuildAt da chan san
                v = occ[i * T : i * T + T, j * T : j * T + T].mean()
                if s.grid[i][j] == 'x':
                    bad += [(i, j, round(float(v), 2))] * bool(v <= 0.2)
                elif s.grid[i][j] == '.':
                    bad += [(i, j, round(float(v), 2))] * bool(v >= 0.3)
        return bad


def cut(im, y0, y1):
    """bo cac hang y0..y1 de vat thap lai ma diem anh van nguyen"""
    a = np.array(im)
    return Image.fromarray(np.concatenate([a[:y0], a[y1:]]), 'RGBA')


def flip(im, lamps, r, col):
    return im.transpose(Image.FLIP_LEFT_RIGHT), [(im.width - x, y, r, col) for x, y in lamps]


LAMP = [(23, 24, 105, 'ffc061')]
DUSK = [(23, 24, 105, 'e09048')]


def lamp():
    return cut(lampost(), 34, 46)


def town(s):
    """MAP_2: pho luc hoang hon, cua so da len den"""
    leaf = [
        leaves('6b2a2a', 'b0522f', 'eb8a3c'),
        leaves('7a4a22', 'c98a35', 'f2c65c'),
        leaves('5a1f33', '9c3440', 'd9655a'),
    ]
    trees = [asset('Tree1', p) for p in leaf]
    bushes = [asset(f'BushOverlay_{k}', leaf[k % 3]) for k in (3, 5, 1)]
    win = lambda l: [(x, y, 36, 'e0a050') for x, y in l]
    low = ((10, 20), (30, 40))
    for name, roof, cx, by, c, fl in (
        ('House1', 'plum', 59, 88, low, 0),
        ('House2', 'red', 198, 88, (), 0),
        ('House1', 'red', 660, 238, low, 0),
        ('House1', 'blue', 928, 128, low, 0),
        ('House4', 'red', 945, 276, (), 1),
        ('House1', 'plum', 928, 387, (), 0),
    ):
        im, w = lit_house(name, roof, c)
        im, w = flip(im, w, 36, 'e0a050') if fl else (im, win(w))
        assert s.put(im, cx, by, lamps=w, force=by < 100 or cx > 900), name
    s.put(trees[0], 330, 88, force=True)
    s.put(trees[1], 435, 88, force=True)
    assert s.put(asset('Tent3'), 555, 209)
    assert s.put(trees[1], 32, 387)
    assert s.put(asset('Decor14', ROOF['plum']), 30, 448)
    for i, j in (
        (6, 11), (5, 10), (11, 8), (11, 15), (11, 20), (11, 26), (16, 5),
        (16, 24), (12, 2), (6, 5), (17, 9), (7, 1), (7, 28), (11, 28),
    ):
        assert s.tile(lamp(), i, j, sh=0.5, lamps=DUSK), (i, j)
    for x, y, k in (  # la rung
        (330, 90, 0), (435, 90, 1), (32, 390, 1), (660, 210, 0), (100, 190, 2), (560, 350, 0), (800, 480, 1),
    ):
        for _ in range(110):
            u, v = s.r.gauss(x, 42), s.r.gauss(y, 22)
            s.c.px([(u, v), (u + 1, v)], s.r.choice(list(leaf[k].values())))
    beds = [flowerbed(k, c) for k, c in enumerate((['e0587a', 'ffc0cc'], ['fdd179', 'eb8a3c'], ['b08fbf', 'e6c9f0']))]
    long = flowerbed(9, ['e0587a', 'fdd179', 'e6c9f0'], 60)
    for i, j, im, w in (
        (11, 10, long, 2),
        (11, 12, asset('Decor2'), 2),
        (11, 22, long, 2),
        (7, 11, asset('Decor2'), 2),
        (16, 25, bushes[1], 2),
    ):
        assert s.tile(im, i, j, w), (i, j)
    s.scatter(
        [
            (pumpkins(1), ()),
            (beds[0], ()),
            (barrel(), ()),
            (bushes[2], ()),
            (asset('Box3'), ()),
            (beds[1], ()),
            (bench(), ()),
            (pumpkins(4), ()),
            (barrel(['1f4a78', '2f6f9f', '58a8cc', 'a8e4f4']), ()),
            (beds[2], ()),
            (asset('Decor6'), ()),
            (asset('StoneOverlay_12'), ()),
        ]
    )


def shifted(m, n):
    """m noi rong n diem anh"""
    for _ in range(n):
        m = C._grow(m)
    return m


def water(s, m, ramp, seed):
    """to mat na m thanh nuoc: dai mau + vet sang ngang"""
    q = noise(W, H, 26, seed) * 0.7 + noise(W, H, 9, seed + 1) * 0.3
    idx = np.clip(((q - 0.25) / 0.5 * 3).astype(int), 0, 2)
    s.c.a[m, :3] = np.array([rgb(c) for c in ramp], np.uint8)[idx[m]]
    yy, xx = np.mgrid[0:H, 0:W]
    gl = m & (yy % 4 == 0) & (np.roll(noise(W, H, 7, seed + 2), 3, 0) > 0.72)
    s.c.a[gl, :3] = rgb(ramp[3])


def ripples(s, m, n, col):
    """vong nuoc mua"""
    p = np.argwhere(m)
    for _ in range(n):
        y, x = p[s.r.randrange(len(p))]
        w = s.r.choice((3, 4, 6))
        for k in range(24):
            a = k * math.pi / 12
            X, Y = int(round(x + math.cos(a) * w)), int(round(y + math.sin(a) * w * 0.5))
            if 0 <= X < W and 0 <= Y < H and m[Y, X]:
                s.c.a[Y, X, :3] = rgb(col)


def puddle(s, cx, cy, rx, ry, seed, mark=True):
    yy, xx = np.mgrid[0:H, 0:W]
    q = np.hypot((xx - cx) / rx, (yy - cy) / ry) + (noise(W, H, 7, seed) - 0.5) * 0.6
    s.c.a[q < 1.18, :3] = rgb('3a3a3c')
    m = q < 1
    water(s, m, ['5b7690', '7490a8', '93aec2', 'd4e6ee'], seed)
    s.c.a[(q >= 0.88) & m & (yy < cy), :3] = rgb('43596f')
    ripples(s, m, 2, 'd4e6ee')
    if mark:
        s.paint |= m


def fields(s):
    """MAP_3: ruong bac thang ngap nuoc, troi mua"""
    blocked = np.array([[ch == 'x' for ch in l] for l in s.grid])
    big = np.kron(blocked, np.ones((T, T))) > 0
    # bo o le: chi giu cum rong tu 2x2 o
    core = np.zeros((18, 32), bool)
    for i in range(17):
        for j in range(31):
            if blocked[i : i + 2, j : j + 2].all():
                core[i : i + 2, j : j + 2] = True
    f = noise(W, H, 9, 31)
    P = np.kron(core, np.ones((T, T))) > 0
    P &= ~shifted(~big, 1)
    yy, xx = np.mgrid[0:H, 0:W]
    knoll = np.zeros((H, W), bool)  # go dat kho duoi nha va luy tre
    for cx, cy, rx, ry in (
        (768, 268, 96, 34), (62, 396, 84, 30), (505, 112, 46, 22),
        (908, 304, 56, 28), (330, 500, 60, 24), (655, 118, 34, 15),
        (930, 202, 34, 16), (560, 94, 30, 14), (170, 516, 40, 16), (60, 250, 26, 14),
    ):
        knoll |= np.hypot((xx - cx) / rx, (yy - cy) / ry) + (f - 0.5) * 0.4 < 1
    w = (noise(W, H, 40, 71) - 0.5) * 26 + (noise(W, H, 8, 72) - 0.5) * 5
    band = np.floor((s.d + w - 30) / 44).astype(int)
    along = np.floor((xx * 0.84 + yy * 0.54 + w + band * 67) / 178).astype(int)
    lab = np.where(P & ~knoll, (band + 2) * 64 + along + 1, 0)
    edge = np.zeros((H, W), bool)
    for a in range(-2, 3):
        for b in range(-2, 3):
            edge |= np.roll(lab, (a, b), (0, 1)) != lab
    land = lab > 0
    rim = land & shifted(~land, 3) | land & shifted(~land, 6) & (f > 0.52)
    bank = land & (edge | rim)
    inner = land & ~bank
    kind = (lab * 7 + band * 3) % 5
    wet, young, ripe = inner & (kind < 2), inner & ((kind == 2) | (kind == 4)), inner & (kind == 3)
    s.paint |= land
    water(s, wet | young, ['5a7590', '6d8aa2', '89a5b8', 'cde0ea'], 5)
    tx = xx + (yy // 7 % 2) * 3
    tuft = lambda px, py: (tx % 7 == px) & (yy % 7 == py)
    s.c.a[young & (tuft(2, 5) | tuft(3, 5) | tuft(4, 5)), :3] = rgb('35503f')
    for (px, py), col in (
        ((3, 4), '4c8446'), ((3, 3), '6fae50'), ((2, 2), 'a4d46a'), ((4, 2), '8cc25a'), ((3, 2), '6fae50'),
    ):
        s.c.a[young & tuft(px, py), :3] = rgb(col)
    g = noise(W, H, 5, 77) * 0.5 + np.random.RandomState(4).rand(H, W) * 0.5
    rice = np.array([rgb(c) for c in ('3f7040', '5a9348', '7fb552', 'b4d868')], np.uint8)
    s.c.a[ripe, :3] = rice[np.clip((g * 4).astype(int) - (yy % 6 == 0) - (yy % 6 == 1) + (yy % 6 == 3), 0, 3)][ripe]
    for m, col in (
        (bank, '6b5a44'),
        (bank & (np.roll(inner, -1, 0) | np.roll(inner, -2, 0)), '4a3d38'),
        (bank & (np.roll(inner, 1, 0) | np.roll(inner, 2, 0) | (f > 0.55)), '7f9a58'),
        (inner & (np.roll(bank, 1, 0) | np.roll(bank, 2, 0)), '35495c'),
    ):
        s.c.a[m, :3] = rgb(col)
    ripples(s, wet, 170, 'c4dae6')
    for i, j in ((6, 1), (8, 4), (9, 6), (7, 18), (11, 11), (14, 17), (9, 21), (17, 30)):  # vung nuoc o o le
        w2 = i != 9 and s.x(i, j + 1)
        puddle(s, j * T + (30 if w2 else 15), i * T + 16, 24 if w2 else 10, 8, 40 + i)
        s.used |= {(i, j)} | ({(i, j + 1)} if w2 else set())
    for x, y in (
        (70, 128), (150, 112), (232, 172), (300, 232), (392, 236),
        (470, 290), (560, 352), (640, 350), (700, 408), (800, 470),
        (905, 488),
    ):
        puddle(s, x, y, s.r.randint(8, 17), s.r.randint(4, 7), x, False)  # vung tren duong
    leaf = leaves('1f4238', '3a6a48', '74a058')
    im, wl = lit_house('House4', 'straw')
    s.put(im, 768, 282, 0.3, [(x, y, 45, 'ffc870') for x, y in wl], force=True)
    im, wl = lit_house('House1', 'straw')
    s.put(im, 60, 412, 0.3, [(x, y, 40, 'ffc870') for x, y in wl], force=True)
    for x, y in ((505, 126), (905, 312), (318, 512), (350, 520), (925, 318)):
        s.put(bamboo(x), x, y, 0.3, force=True)
    for x, y in ((655, 122), (930, 205), (170, 520), (560, 96)):
        s.put(asset('Tree1', leaf), x, y, 0.4, force=True)
    s.put(buffalo(), 178, 428, 0.3, force=True)
    s.put(buffalo().transpose(Image.FLIP_LEFT_RIGHT), 560, 176, 0.3, force=True)
    for x, y in ((845, 172), (255, 400), (640, 196)):
        s.put(scarecrow(), x, y, 0.3, force=True)
    for x, y in ((838, 318), (645, 299), (128, 404), (60, 255), (870, 352)):
        s.put(haystack(x), x, y, 0.3, force=True)
    s.put(lamp(), 862, 292, 0, LAMP, force=True)
    s.put(lamp(), 116, 414, 0, LAMP, force=True)
    s.put(lamp(), 945, 385, 0.3, LAMP, force=True)
    s.put(lamp(), 14, 82, 0.3, LAMP, force=True)
    for i in range(18):  # ruong da la vat chan
        for j in range(32):
            if s.x(i, j) and s.paint[i * T : i * T + T, j * T : j * T + T].mean() > 0.3:
                s.used.add((i, j))
    s.scatter([(haystack(3, 0.72), ()), (asset('BushOverlay_1', leaf), ()), (rock(3, R['dstone'], 'moss'), ())])


def manor(s):
    """MAP_4: vuon dinh thu dem trang"""
    yy, xx = np.mgrid[0:H, 0:W]
    px, py = 241, 239  # ao soi trang
    q = np.hypot((xx - px) / 57, (yy - py) / 27) + (noise(W, H, 14, 3) - 0.5) * 0.18
    for lim, col in ((1.06, '4a5478'), (1.02, 'a9b2cc'), (0.94, '4a5478')):
        s.c.a[q < lim, :3] = rgb(col)
    m = q < 0.9
    water(s, m, ['1d3a6b', '27507f', '356a9a', '7fb8dc'], 8)
    s.paint |= q < 1.06
    mo = np.hypot(xx - px + 14, yy - py + 4)
    for lim, col in ((14.5, '4f86b8'), (11.5, 'f3f0d8'), (10, 'fffdf0')):
        s.c.a[(mo < lim) & m, :3] = rgb(col)
    for x, y, r in ((222, 232, 2.4), (231, 239, 1.8), (228, 229, 1.3)):
        s.c.a[np.hypot(xx - x, yy - y) < r, :3] = rgb('d8d6c4')
    for k in range(9):
        x, w = 227 + s.r.randint(-5, 5), s.r.randint(5, 14)
        s.c.line(x - w // 2, 249 + k * 1.6, x + w // 2, 249 + k * 1.6, 'fff3cf' if k % 2 else '7fb8dc')
    for x, y in ((266, 246), (276, 236), (258, 226)):
        s.c.ell(x, y, 5, 3, 'green', sep='1d3a6b')
        s.c.px([(x + 1, y)], 'fdb0c0')
    s.used |= {(i, j) for i in (7, 8) for j in range(6, 10)}
    s.lights += [(px - 14, py, 95, '6c98d8'), (705, 190, 120, '54689c')]

    im = asset('MainCharacter_House')
    a = np.array(im)
    lamps = []
    for x0, y0, x1, y1 in (
        (80, 71, 95, 88), (101, 71, 116, 88), (58, 102, 73, 118), (85, 102, 100, 118), (111, 102, 126, 118),
    ):
        w = a[y0:y1, x0:x1]
        p = w[..., 2].astype(int) > w[..., 0].astype(int) + 14
        lum = w[..., :3].sum(-1).astype(int)
        w[p, :3] = np.array([rgb(c) for c in LIT], np.uint8)[np.clip((lum[p] - 330) // 90, 0, 3)]
        lamps.append(((x0 + x1) / 2, (y0 + y1) / 2 + 3, 42, 'ffca70'))
    hx, hb = 434, 361
    s.put(Image.fromarray(a, 'RGBA'), hx, hb, 0, lamps + [(142, 112, 70, 'ffb860')], force=True)
    gx = hx - 111 + 144  # loi vao cong
    path = (abs(xx - gx) < 13 + (noise(W, H, 5, 9) - 0.5) * 6) & (yy >= 356) & (yy < 391)
    s.c.a[path, :3] = cobble(['8a7a84', 'b5a5a0', 'd6c8b8', 'e6dccb', 'f6f0e2'], 5, 8)[path]
    s.paint |= path
    s.used.add((12, 15))

    runs = [(4, 9, 18), (12, 6, 14), (12, 16, 18)]
    runs += [(i, 10, 10) for i in range(6, 12)] + [(i, 18, 18) for i in range(5, 12)]
    runs += [(5, 10, 10), (10, 20, 20), (11, 20, 20), (12, 20, 20), (10, 25, 25), (11, 25, 25), (12, 25, 25)]
    hg = {(i, j) for i, j0, j1 in runs for j in range(j0, j1 + 1)}
    for i in range(18):
        for j in range(32):
            if (i, j) in hg and (i, j - 1) not in hg:
                n = 1
                while (i, j + n) in hg:
                    n += 1
                assert all(s.x(i, j + k) for k in range(n)), (i, j)
                h = hedge([((i - 1, j + k) in hg, (i + 1, j + k) in hg) for k in range(n)], i * 40 + j)
                s.put(h, j * T + n * T / 2, (i + 1) * T, 0.5, force=True)
    assert s.put(fountain(), 676, 388, 0.4, [(46, 40, 90, '9cc4ff')])
    night = leaves('1f4a48', '3a7564', '74ad84')
    assert s.put(asset('Tree1', night), 705, 239, 0.6)
    assert s.put(statue(), 705, 299, 0.6)
    for i in (7, 12):  # rao sat hai ben cong
        for j in (0, 29):
            s.put(ironfence(3), j * T + 46, (i + 1) * T - 1, 0.4, force=True)
    s.used |= {(i, j) for i in (7, 12) for j in (0, 1, 2, 29, 30, 31)}
    pn = [pine(k, False) for k in (3, 4, 5)]
    for x, y in (
        (22, 100), (62, 118), (24, 150), (60, 176), (20, 200), (62, 212),
        (930, 98), (892, 116), (938, 150), (896, 170), (936, 206),
        (898, 212),
    ):
        s.put(pn[(x + y) % 3], x, y, 0.4, force=True)
    for x, y in (
        (20, 446), (62, 470), (24, 500), (66, 532), (22, 550), (898, 470),
        (938, 446), (936, 500), (896, 532), (940, 552),
    ):
        s.put(pn[(x + y) % 3], x, y, 0.4, force=True)
    for i, j in ((12, 14), (12, 16)):
        s.put(lamp(), j * T + 15 + (3 if j == 14 else -3), 391, 0, LAMP, force=True)
    for i, j in ((11, 1), (6, 19), (10, 19), (11, 30), (9, 7), (17, 6), (17, 25)):
        assert s.tile(lamp(), i, j, sh=0.4, lamps=LAMP), (i, j)
    for x, y in ((80, 239), (876, 239), (80, 389), (876, 389)):
        s.put(lamp(), x, y, 0, LAMP, force=True)
    leaf = ['235248', '37745a', '5f9d72', '8fc48e']
    rose = [flowerbed(20 + k, c, 30, leaf) for k, c in enumerate((['e0587a', 'ffc0cc'], ['e8ecff', 'b4c0ec']))]
    pool = [rose[0], rose[1], topiary(1, 1), topiary(0, 2), urn(), topiary(2, 3)]
    # vuon doi xung: hang chan trong hoa, hang le xen cay tia va binh da
    pick = lambda i, j: j % 2 if i % 2 == 0 else 2 + (j + i // 2) % 2 * (2 if i % 4 == 1 else 1)
    s.scatter([(im, ()) for im in pool], pick)


OLD = {
    'MAP_2': dict(
        file='map2', name='town', seed=7, draw=town, shadow=(1.25, 0.42, (0.66, 0.52, 0.66)),
        wp=[[(3.5, -1.5), (3.5, 26.5), (8.5, 26.5), (8.5, 4.5), (13.5, 4.5), (13.5, 32.5)]],
        ground=['9f7e51', 'a78757', 'b1905e', 'b99965', 'c3a671'],
        path=lambda: setts(['5a4660', '7f6478', '9c8090', 'b59ba2', 'd6bfb8'], 7),
        kerb=['4a3a52', 'c9b2ae', 'e6d2c4'],
        tufts=['9a8a4c', 'd9c07a', '8a6a44'], specks=['eb8a3c', 'c9592f', 'f2c65c'],
        keys='ambient eeb49c\nfog ffb478 24\nsoil b1905e\nweather clear\n',
    ),
    'MAP_3': dict(
        file='map3', name='fields', seed=15, draw=fields, shadow=(0.3, 0.25, (0.74, 0.78, 0.84)),
        wp=[[(3.5, -1.5), (3.5, 5.5), (5.5, 5.5), (5.5, 9.5), (7.5, 9.5), (7.5, 13.5), (9.5, 13.5), (9.5, 17.5),
             (11.5, 17.5), (11.5, 21.5), (13.5, 21.5), (13.5, 25.5), (15.5, 25.5), (15.5, 32.5)]],
        ground=['567f52', '5f8a57', '69955e', '749f66', '82ac70'],
        path=None, kerb=None, tufts=['7fb552', '35503f', '8cc25a'], specks=['b4d868', '35503f', 'd4e6ee'],
        keys='ambient a2b0c4\nfog c4d4e0 40\nsoil 69955e\nweather rain\n',
    ),
    'MAP_4': dict(
        file='map4', name='manor', seed=5, draw=manor, shadow=(0.55, 0.3, (0.6, 0.62, 0.72)),
        wp=[[(8.5, -1.5), (8.5, 3.5), (k, 3.5), (k, 27.5), (8.5, 27.5), (8.5, 32.5)] for k in (2.5, 14.5)],
        ground=['315b50', '376556', '3f6f5d', '487964', '54866d'],
        path=lambda: setts(['333351', '595a7b', '727494', '898ba6', 'a9abbe'], 12, 20, 15),
        kerb=['2e2e4f', '959db4', 'bec3d3'],
        tufts=['69a878', '2f6853', '7fbf8c'], specks=['e8ecff', '69a878', '9cc4ff'],
        keys='ambient 7d8ad2\nfog 8c9ce0 26\nsoil 3f6f5d\nweather clear\n',
    ),
}  # fmt: skip


def mud():
    """duong dat uot co vet banh xe"""
    q = noise(W, H, 24, 61) * 0.45 + noise(W, H, 8, 62) * 0.35 + noise(W, H, 3, 63) * 0.2
    ramp = np.array([rgb(c) for c in ('634a3e', '775a48', '8a6a53', '9b7a5f', 'b09070')], np.uint8)
    return ramp[np.clip(((q - 0.28) / 0.44 * 5).astype(int), 0, 4)]


def old(mid):
    t = OLD[mid]
    s = Scene(mid, t)
    a, e = s.c.a, s.d + (0 if t['kerb'] else (noise(W, H, 6, 91) - 0.5) * 8)
    n = noise(W, H, 46, t['seed']) * 0.55 + noise(W, H, 17, t['seed'] + 1) * 0.3 + noise(W, H, 5, t['seed'] + 2) * 0.15
    lv = np.clip(((n - 0.28) / 0.44 * 5).astype(int), 0, 4)
    yy, xx = np.mgrid[0:H, 0:W]
    if mid == 'MAP_4':  # co cat thanh soc
        lv = np.clip(lv // 2 + 1 + (xx // T + yy // T) % 2, 0, 4)
    a[..., :3] = np.array([rgb(c) for c in t['ground']], np.uint8)[lv]
    for _ in range(1500):
        x, y = s.r.randrange(W), s.r.randrange(H)
        if s.r.random() < 0.6:
            s.c.px([(x, y), (x, y - 1), (x + 2, y), (x + 2, y - 1), (x + 2, y - 2), (x + 4, y)], s.r.choice(t['tufts']))
        else:
            s.c.px([(x, y), (x + 1, y)], s.r.choice(t['specks']))
    a[(e >= 29) & (e < 31.5), :3] = (a[(e >= 29) & (e < 31.5), :3] * 0.62).astype(np.uint8)
    road = e < 30
    a[road, :3] = (t['path'] or mud)()[road]
    if t['kerb']:
        k = (e >= 25.5) & (e < 30)
        a[k, :3] = rgb(t['kerb'][1])
        a[k & (e < 27), :3] = rgb(t['kerb'][0])
        a[k & (e > 28.5), :3] = rgb(t['kerb'][2])
        a[k & (((xx + 5) % 15 == 0) | ((yy + 5) % 15 == 0)) & (e >= 27), :3] = rgb(t['kerb'][0])
    else:
        for c0, w in ((10, 2.2), (17, 1.4)):
            ru = road & (abs(s.d + (noise(W, H, 20, 64) - 0.5) * 5 - c0) < w) & (noise(W, H, 13, 65) > 0.3)
            a[ru, :3] = (a[ru, :3] * 0.78).astype(np.uint8)
        a[road & (e > 27), :3] = rgb('4f3b34')
        for _ in range(260):
            x, y = s.r.randrange(W - 3), s.r.randrange(H - 2)
            if e[y, x] < 25:
                s.c.px([(x, y), (x + 1, y), (x, y + 1)], s.r.choice(('a78768', 'bcad9f', '87857c')))
                s.c.px([(x + 1, y + 1)], '3d3333')
    t['draw'](s)
    bad = s.finish(t['name'])
    p = f"{ROOT}/Tower/data/{t['file']}.txt"
    lines = [
        l for l in open(p, encoding='utf-8').read().split('\n')
        if l.split(' ')[0] not in ('background', 'ambient', 'fog', 'soil', 'weather', 'light')
    ]  # fmt: skip
    i = lines.index('endlayout') + 1
    add = f"background assets/new/bg_{t['name']}.png\n{t['keys']}" + ''.join(
        f'light {int(x * 2)} {int(y * 2)} {q * 2} {col}\n' for x, y, q, col in s.lights
    )
    with open(p, 'w', encoding='utf-8', newline='\n') as f:
        f.write('\n'.join(lines[:i]) + '\n' + add + '\n'.join(lines[i:]))
    assert not bad, f'{mid}: hinh khong khop luoi, (hang, cot, phan bi che): {bad}'
    print(mid, 'den', len(s.lights))


if __name__ == '__main__':
    for m in TH:
        make(m)
    for m in OLD:
        old(m)
