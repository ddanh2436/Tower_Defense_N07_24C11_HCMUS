"""Nen 960x540 cua map 9 (Dam Lay), map 10 (Nui Lua); ghi ca Tower/data/map9.txt, map10.txt.

Dang re duoc / cot bazan theo anh PD/CC0 (README, muc "Anh tham khao"). Chay: python tools/make_wild_maps.py"""

import math
import random

from pix import *
from make_maps import belltower, cobble, gate, lampost, noise, pathdist, rock

T, W, H = 30, 960, 540
YY, XX = np.mgrid[0:H, 0:W]


def colours(ramp, v):
    return np.array([rgb(c) for c in ramp], np.uint8)[np.clip((v * len(ramp)).astype(int), 0, len(ramp) - 1)]


def fbm(seed):
    n = noise(W, H, 46, seed) * 0.55 + noise(W, H, 17, seed + 1) * 0.3 + noise(W, H, 5, seed + 2) * 0.15
    return np.clip((n - 0.28) / 0.44, 0, 0.999)


def mangrove(seed):
    """goc duoc: than nho tren chum re chong vong xuong nuoc, tan la day"""
    c = C(76, 80)
    r = random.Random(seed)
    root = ['3d3333', '734c44', 'a57855', 'bcad9f']
    for k, spread in ((-1, 30), (1, 30), (-1, 20), (1, 21), (-1, 9), (1, 11)):
        hx, hy = 38 + k * spread * 0.62, 48 + r.randint(-3, 4)
        c.cap(38, 42 + r.randint(-4, 3), hx, hy, 2.4, 1.9, root, sep=K)
        c.cap(hx, hy, 38 + k * spread + r.randint(-2, 2), 70 + r.randint(-2, 4), 1.9, 1, root, sep=K)
    c.cap(38, 46, 38, 28, 4.4, 3.6, root, sep=K)
    leaf = ['16332c', '235248', '37745a', '5f9d72']
    for x, y, s in ((24, 26, 13), (52, 27, 13), (38, 17, 15), (30, 31, 9), (47, 33, 9), (38, 29, 11)):
        c.ell(x + r.randint(-2, 2), y + r.randint(-2, 2), s, s * 0.72, leaf, sep=leaf[0])
    for _ in range(60):
        x, y = r.randint(14, 62), r.randint(8, 38)
        c.line(x, y, x + 2, y, r.choice(['5f9d72', '8fc48e', '16332c']), only=True)
    return c.outline().img()


def reeds(seed):
    c = C(30, 34)
    r = random.Random(seed)
    for _ in range(11):
        x = r.randint(6, 23)
        top = r.randint(4, 18)
        c.line(x, 31, x + r.randint(-3, 3), top, r.choice(['819447', 'a6b04f', '44702d']))
        if r.random() < 0.35:
            c.cap(x, top + 1, x, top + 7, 1.6, 1.6, 'wood', sep=K)
    return c.outline().img()


def columns(seed, big=True):
    """cot bazan luc giac xep cum, mat cat sang hon than"""
    c = C(72, 78)
    r = random.Random(seed)
    body = ['14161f', '262a38', '3b4052', '545a6e']
    cols = [(20, 30), (34, 20), (49, 27), (27, 42), (43, 40), (56, 46), (13, 48)][: 7 if big else 4]
    for x, y in sorted(cols, key=lambda p: p[1]):
        top = y + r.randint(-6, 8)
        base = min(74, top + r.randint(24, 34))
        c.flat([(x - 8, top), (x - 3, top + 3), (x - 3, base + 3), (x - 8, base)], body[2], sep=K)
        c.flat([(x - 3, top + 3), (x + 4, top + 3), (x + 4, base + 3), (x - 3, base + 3)], body[1])
        c.flat([(x + 4, top + 3), (x + 8, top), (x + 8, base), (x + 4, base + 3)], body[0])
        c.flat([(x - 8, top), (x - 3, top - 4), (x + 4, top - 4), (x + 8, top), (x + 4, top + 3), (x - 3, top + 3)],
               body[3], sep=K)
        c.line(x - 6, top, x, top - 2, '87857c', only=True)
        for yy in range(top + 10, base, 9):
            c.line(x - 8, yy, x - 3, yy + 3, body[0], only=True)
    return c.outline().img()


def deadtree(seed):
    c = C(48, 66)
    r = random.Random(seed)
    wd = ['0c0f2a', '303843', '50505c', '7c7a80']
    c.cap(24, 62, 23, 28, 4.6, 2.6, wd, sep=K)
    for y, k in ((42, -1), (34, 1), (28, -1), (28, 1)):
        x, yy = 24 + k * r.randint(9, 18), y - r.randint(10, 20)
        c.cap(23, y, x, yy, 2.2, 0.8, wd, sep=K)
        c.cap((23 + x) / 2, (y + yy) / 2, x - k * 2, yy - 9, 1.2, 0.6, wd, sep=K)
    return c.outline().img()


class Map:
    def __init__(s, mid, name, seed, wp, kind, zones):
        s.mid, s.name, s.seed, s.wp = mid, name, seed, wp
        s.r = random.Random(seed)
        s.d = pathdist(wp)
        s.kind, s.zones = kind, zones  # (x, y, rong, cao) theo toa do anh, dung mot doan duong thang
        s.items, s.lights = [], []
        s.grid = [[0] * 32 for _ in range(18)]
        for i in range(18):
            for j in range(32):
                if s.d[i * T + 15, j * T + 15] < 30:
                    s.grid[i][j] = 1

    def near(s, i, j):
        return s.d[i * T + 15, j * T + 15]

    def block(s, i0, j0, i1, j1):
        for i in range(max(0, i0), min(18, i1 + 1)):
            for j in range(max(0, j0), min(32, j1 + 1)):
                if s.grid[i][j] == 0:
                    s.grid[i][j] = 64

    def free(s, i, j, m=46):
        return 0 <= i < 18 and 0 <= j < 32 and s.grid[i][j] == 0 and s.near(i, j) > m

    def add(s, im, cx, by, sh=1.0):
        s.items.append((by, im, cx, sh))

    def fits(s, im, cx, by, steal=999):
        """vat khong duoc che duong hay che o dat tru: tru ve de len nen nen se thanh hai hinh chong nhau.
        O cach duong hon 'steal' thi duoc phep chiem luon."""
        took = []
        x, y = int(cx - im.width / 2), int(by - im.getbbox()[3])
        full = Image.new('L', (W, H))
        full.paste(im.getchannel('A'), (x, y))
        m = np.asarray(full) > 0
        if m[s.d < 30].sum() > 12:
            return False
        for i in range(max(0, y // T), min(18, (y + im.height) // T + 1)):
            for j in range(max(0, x // T), min(32, (x + im.width) // T + 1)):
                if s.grid[i][j] == 0 and m[i * T : i * T + T, j * T : j * T + T].mean() > 0.08:
                    if s.near(i, j) <= steal:
                        return False
                    took.append((i, j))
        for i, j in took:
            s.grid[i][j] = 64
        return True

    def own(s, i, j, im, cx, by, sh=1.0):
        """dat vat vao o (i, j) va khoa o do; khong vua thi thoi"""
        s.grid[i][j] = 64
        if s.fits(im, cx, by):
            s.add(im, cx, by, sh)
            return True
        s.grid[i][j] = 0
        return False

    def landmarks(s):
        er, ec = s.wp[0][0], s.wp[-1][0]
        s.add(gate(['303843', '4c5a72', '6c81a1', '94a3bb'], ['2c2f5a', '4a3f7a']), 12, int((er + 0.5) * T) + 44, 0)
        s.block(int(er) - 1, 0, int(er) - 1, 0)
        bx, by = 30.0 * T + 8, int((ec - 1) * T) + 8
        s.add(belltower(False), bx, by)
        s.block(int(ec) - 4, 28, int(ec) - 1, 31)
        s.lights += [(bx, by - 46, 150, 'ffc870'), (bx - 44, by - 78, 60, 'ffd890'), (12, int((er + 0.5) * T) + 6, 90, 'ff5a6a')]

    def save(s, ground, keys):
        base = ground.convert('RGBA')
        shw = np.array(base).astype(float)
        for by, im, cx, sh in s.items:
            if sh <= 0:
                continue
            bb = im.getbbox()
            rr = (bb[2] - bb[0]) * 0.4 * sh + 3
            q = np.hypot((XX - cx - rr * 0.35) / (rr * 1.15), (YY - by + 3) / (rr * 0.42))
            f = np.where(q < 0.82, 0.62, np.where((q < 1) & ((XX + YY) % 2 == 0), 0.7, 1.0))
            shw[..., :3] *= f[..., None]
        base = Image.fromarray(shw.astype(np.uint8), 'RGBA')
        for by, im, cx, sh in sorted(s.items, key=lambda q: q[0]):
            layer = Image.new('RGBA', base.size)
            layer.paste(im, (int(cx - im.width / 2), int(by - im.getbbox()[3])))
            base.alpha_composite(layer)
        base.convert('RGB').save(f'{OUT}/bg_{s.name}.png')
        base.resize((480, 270), Image.BOX).convert('RGB').crop((96, 0, 416, 270)).save(f'{OUT}/thumb_{s.name}.png')
        with open(f"{ROOT}/Tower/data/map{s.mid[4:]}.txt", 'w', newline='\n') as f:
            f.write(f'[{s.mid}]\nlayout\n' + '\n'.join(' '.join(map(str, q)) for q in s.grid) + '\nendlayout\n')
            f.write(f'background assets/new/bg_{s.name}.png\n{keys}')
            f.write(''.join(f'waypoint {a} {b}\n' for a, b in s.wp))
            f.write(''.join(f'zone {s.kind} {x * 2} {y * 2} {w * 2} {h * 2}\n' for x, y, w, h in s.zones))
            f.write(''.join(f'light {int(x * 2)} {int(y * 2)} {q * 2} {col}\n' for x, y, q, col in s.lights))
            f.write(f'[/{s.mid}]\n')
        near = sum(s.grid[i][j] == 0 and s.near(i, j) < 90 for i in range(3, 15) for j in range(32))
        print(s.mid, 'o xay duoc', sum(v == 0 for q in s.grid for v in q), 'sat duong', near)


def swamp():
    m = Map('MAP_9', 'swamp', 91,
            [(4.5, -1.5), (4.5, 8.5), (12.5, 8.5), (12.5, 16.5), (5.5, 16.5), (5.5, 24.5), (11.5, 24.5), (11.5, 32.5)],
            'mud', [(237, 166, 66, 208), (286, 357, 208, 66), (717, 166, 66, 208)])
    wob = (noise(W, H, 9, 5) - 0.5) * 16
    land = (m.d + wob < 62) | ((noise(W, H, 62, 17) + (noise(W, H, 15, 18) - 0.5) * 0.3 > 0.54) & (m.d + wob < 150))
    g = colours(['16282c', '1d3436', '264140', '2f4f49'], fbm(31))  # nuoc duc
    g[land] = colours(['3d4f33', '48603a', '547043', '63824c', '75955a'], fbm(41))[land]
    edge = Image.fromarray((land * 255).astype(np.uint8))
    a = np.array(edge) > 0
    grow = a.copy()
    for _ in range(3):
        grow = C._grow(grow)
    g[grow & ~a] = rgb('5d4a38')  # bo bun
    ripple = ~grow & (noise(W, H, 4, 7) > 0.66) & (YY % 7 == 0)
    g[ripple] = rgb('4f7a6e')
    road = m.d + wob * 0.25 < 29.5
    g[(m.d + wob * 0.25 >= 29.5) & (m.d + wob * 0.25 < 32)] = rgb('2b2620')
    g[road] = cobble(['3d3128', '5c4a38', '76603f', '8a7350', 'a89068'], 9, 12)[road]
    c = C(W, H)
    c.a[..., :3] = g
    c.a[..., 3] = 255
    r = m.r
    for x, y, w, h in m.zones:  # khuc duong chim: da van lo mo duoi bun, coc go danh dau hai mep
        out = np.hypot(np.maximum(np.maximum(x - XX, XX - x - w), 0), np.maximum(np.maximum(y - YY, YY - y - h), 0))
        dd = out + (noise(W, H, 8, 23) - 0.5) * 14
        wet, sunk = dd < 7, (dd < 1.5) & (m.d < 31)
        c.a[wet & ~sunk, :3] = c.a[wet & ~sunk, :3] * 0.45 + np.array(rgb('4a3826')) * 0.55
        deep = noise(W, H, 13, 29)
        k = np.where(deep > 0.6, 0.06, np.where(deep > 0.46, 0.22, 0.4))[..., None]  # phan da con thay
        mud = c.a[..., :3] * k + np.array(rgb('38291f')) * (1 - k)
        c.a[sunk, :3] = mud[sunk]
        rim = sunk & C._grow(~sunk)
        c.a[rim, :3] = rgb('8a7350')
        shine = sunk & (noise(W, H, 5, 37) > 0.7) & (YY % 5 == 0)
        c.a[shine, :3] = rgb('a08a63')
        vert = h > w
        for q in range(8, (h if vert else w) - 4, 25):
            for e in (-2, (w if vert else h) + 2):
                a0, b0 = (x + e, y + q) if vert else (x + q, y + e)
                c.cap(a0, b0 + 3, a0, b0 - 7, 1.9, 1.7, 'wood', sep=K)
                c.px([(a0 - 1, b0 - 9), (a0, b0 - 9), (a0 + 1, b0 - 9)], 'e8d0a0')
    for _ in range(2200):
        x, y = r.randrange(W), r.randrange(H)
        if land[y, x] and m.d[y, x] > 36:
            c.px([(x, y), (x, y - 1), (x + 2, y), (x + 2, y - 2)], r.choice(['8ba85c', '33452b', '9bb566']))
    for _ in range(120):  # la sung
        x, y = r.randrange(8, W - 8), r.randrange(8, H - 8)
        if not grow[y - 6:y + 6, x - 8:x + 8].any():
            c.ell(x, y, r.uniform(4, 7), r.uniform(2.6, 3.8), 'green', sep='16282c')
            if r.random() < 0.25:
                c.ell(x + 1, y - 1, 2, 1.6, ['b55945', 'e08a9a', 'ffc0cc', 'fff3cf'], sep=K)
    for i in range(18):
        for j in range(32):
            if m.grid[i][j] == 0 and not a[i * T + 3:i * T + 28, j * T + 3:j * T + 28].mean() > 0.8:
                m.grid[i][j] = 64
    m.landmarks()
    trees = [mangrove(k) for k in range(5)]
    grass = [reeds(k) for k in range(4)]
    cells = [(i, j) for i in range(18) for j in range(32)]
    r.shuffle(cells)
    taken = []
    for i, j in cells:
        x, y = j * T + 15, i * T + 26
        hud = (i < 3) or (i > 14 and (j < 7 or 10 < j < 21))
        if m.grid[i][j] == 64 and m.near(i, j) > 58 and all(math.hypot(x - p, y - q) > 52 for p, q in taken):
            tree = r.choice(trees)
            if r.random() < (0.9 if hud else 0.8) and m.fits(tree, x, y + 8, 70):
                m.add(tree, x, y + 8, 0.6)
                taken.append((x, y))
        elif m.grid[i][j] == 64 and m.near(i, j) > 36 and r.random() < 0.3:
            q = (r.choice(grass), x + r.randint(-8, 8), y + r.randint(-4, 4))
            if m.fits(*q):
                m.add(*q, 0)
    k = 0
    for i, j in cells:  # den va go muc tren dat lien
        if m.free(i, j, 46) and r.random() < 0.07:
            x, y = j * T + 15, (i + 1) * T - 2
            if k % 2:
                k += m.own(i, j, reeds(k), x, y, 0)
            elif m.own(i, j, lampost(), x, y, 0.5):
                m.lights.append((x + 8, y - 32, 100, 'ffc061'))
                k += 1
    m.save(c.img(), 'ambient 8fa0b0\nfog b8d8c0 40\nsoil 547043\nweather rain\n')


def volcano():
    m = Map('MAP_10', 'volcano', 101,
            [(13.5, -1.5), (13.5, 6.5), (5.5, 6.5), (5.5, 14.5), (11.5, 14.5), (11.5, 22.5), (4.5, 22.5), (4.5, 28.5),
             (9.5, 28.5), (9.5, 32.5)],
            'lava', [(177, 210, 66, 180), (417, 180, 66, 180), (657, 165, 66, 180)])
    g = colours(['23202a', '2c2932', '36323b', '403b43', '4b454b'], fbm(7))  # tro va bazan
    rope = (np.sin((XX * 0.09 + YY * 0.05) + noise(W, H, 34, 9) * 14) > 0.93) & (noise(W, H, 60, 12) > 0.56)
    g[rope] = rgb('17161d')
    wob = (noise(W, H, 6, 91) - 0.5) * 6
    e = m.d + wob
    g[(e >= 29.5) & (e < 33)] = rgb('14131a')
    road = e < 29.5
    g[road] = cobble(['4a3f3c', '6e6058', '8b7b6e', '9d8d7e', 'bcab98'], 17)[road]
    c = C(W, H)
    c.a[..., :3] = g
    c.a[..., 3] = 255
    r = m.r
    for _ in range(2600):
        x, y = r.randrange(W), r.randrange(H)
        if m.d[y, x] > 36:
            c.px([(x, y)], r.choice(['636663', '17161d', '87857c', '5a3a34']))

    def fissure(x0, y0, x1, y1, width, seed, n=14):
        q = random.Random(seed)
        pts = [(x0 + (x1 - x0) * i / n + (q.uniform(-6, 6) if 0 < i < n else 0),
                y0 + (y1 - y0) * i / n + ((i % 2 * 2 - 1) * q.uniform(2, 6) if 0 < i < n else 0)) for i in range(n + 1)]
        for w, col in ((width + 2.4, '17161d'), (width, '6e2620'), (width * 0.55, 'c9522c'), (width * 0.2, 'f0ad4e')):
            for i, (p0, p1) in enumerate(zip(pts, pts[1:])):
                thin = 1 - 0.6 * abs(i - (n - 1) / 2) / (n / 2)  # thon hai dau
                c.cap(p0[0], p0[1], p1[0], p1[1], w * thin, w * thin, [col] * 4, sep=None)

    for k, (x, y, w, h) in enumerate(m.zones):  # khe chay doc long duong, nhanh ngang cham hai mep: khong lan ra o tru
        cx = x + w / 2
        fissure(cx - 5, y + 8, cx + 5, y + h - 8, 8, 40 + k)
        for i, e in enumerate((0.24, 0.42, 0.6, 0.78)):
            fissure(cx, y + h * e, cx + (27 if i % 2 else -27), y + h * e + (12 if i < 2 else -12), 4.4, 60 + k * 4 + i, 4)
        m.lights += [(cx, y + h * 0.3, 70, 'ff7a30'), (cx, y + h * 0.7, 70, 'ff7a30')]
    # ho dung nham o goc xa duong
    for px, py, rx, ry in ((372, 470, 58, 30), (560, 118, 46, 24), (905, 470, 50, 34)):
        dd = np.hypot((XX - px) / rx, (YY - py) / ry) + (noise(W, H, 12, 3) - 0.5) * 0.45
        dd[m.d < 46] = 9
        for lim, col in ((1.15, '17161d'), (1.0, '5a1f1c'), (0.86, 'b22d2d'), (0.66, 'eb7a32'), (0.34, 'fdd179')):
            c.a[dd < lim, :3] = rgb(col)
        crust = (dd < 0.86) & (noise(W, H, 9, int(px)) > 0.66)
        c.a[crust, :3] = rgb('3b2026')
        for i in range(18):
            for j in range(32):
                if m.grid[i][j] == 0 and dd[i * T + 15, j * T + 15] < 1.2:
                    m.grid[i][j] = 64
        m.lights.append((px, py, 130, 'ff6a28'))
    m.landmarks()
    big = [columns(k) for k in range(4)]
    cells = [(i, j) for i in range(18) for j in range(32)]
    r.shuffle(cells)
    k = 0
    for i, j in cells:
        if m.free(i, j, 66) and m.free(i, j + 1, 66) and m.free(i - 1, j, 66) and r.random() < 0.34:
            was = [q[:] for q in m.grid]
            q = (r.choice(big), (j + 1) * T, (i + 1) * T - 1)
            m.block(i - 1, j, i, j + 1)
            if m.fits(*q):
                m.add(*q)
            else:
                m.grid = was
    for i, j in cells:
        if not m.free(i, j, 44):
            continue
        hud = (i < 3) or (i > 14 and (j < 7 or 10 < j < 21))
        if r.random() > (0.6 if hud else 0.22):
            continue
        x, y = j * T + 15, (i + 1) * T - 2
        q = k % 5
        k += 1
        if q == 0:
            m.own(i, j, deadtree(k), x, y)
        elif q == 1:
            m.own(i, j, columns(k, False).resize((44, 48), Image.NEAREST), x, y + 3)
        elif q == 2:
            if m.own(i, j, lampost(), x, y, 0.5):
                m.lights.append((x + 8, y - 32, 105, 'ffc061'))
        else:
            m.own(i, j, rock(k, ['14161f', '303843', '50505c', '7c7a80'], None, r.uniform(0.7, 1.05)), x, y + 4)
    m.save(c.img(), 'ambient a890a8\nfog d0784a 20\nsoil 4b454b\nweather clear\n')


if __name__ == '__main__':
    swamp()
    volcano()
