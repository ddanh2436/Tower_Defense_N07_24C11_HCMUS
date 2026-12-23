"""Bo ve pixel nho: moi bo phan la mot mat na + dai mau, do bong theo phap tuyen, vien #0c0f2a.

Can: pip install pillow numpy. Cac script make_*.py chay tu thu muc nao cung duoc, ket qua ghi vao Tower/assets/new."""

import math
import os
import random

import numpy as np
from PIL import Image, ImageDraw

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
OUT = ROOT + '/Tower/assets/new'
K = '0c0f2a'


def rgb(h):
    return tuple(int(h[i : i + 2], 16) for i in (0, 2, 4))


R = dict(
    pink=['b55945', 'eb9661', 'f2b888', 'fee1b8'],
    steel=['405273', '6c81a1', 'bbc3d0', 'f1f6f0'],
    dsteel=['303843', '405273', '6c81a1', 'bbc3d0'],
    wood=['3d3333', '734c44', 'b55945', 'a57855'],
    dwood=['3d3333', '593e47', '734c44', '7a5859'],
    stone=['636663', '87857c', 'bcad9f', 'd5d6db'],
    dstone=['303843', '636663', '87857c', 'bcad9f'],
    red=['593e47', 'b22d2d', 'df3532', 'eb9661'],
    robe=['0c0f2a', '303843', '405273', '6c81a1'],
    green=['44702d', '819447', 'a6b04f', 'c5cf4d'],
    orange=['b55945', 'eb9661', 'f2b888', 'fee1b8'],
    gold=['b55945', 'de9f47', 'fee1b8', 'f1f6f0'],
    cream=['a57855', 'bcad9f', 'fee1b8', 'f1f6f0'],
    bat=['303843', '593e47', '7a5859', 'a57855'],
    leather=['3d3333', '734c44', 'a57855', 'f2b888'],
    moss=['303843', '44702d', '819447', 'a6b04f'],
)
LIGHT = np.array([-0.5, -0.68, 0.55])
LIGHT = LIGHT / np.linalg.norm(LIGHT)


class C:
    def __init__(s, w, h=None):
        s.w, s.h = w, h or w
        s.a = np.zeros((s.h, s.w, 4), np.uint8)
        s.yy, s.xx = np.mgrid[0 : s.h, 0 : s.w].astype(float)

    # To mat na m theo dai mau: huong mat (nx, ny, nz) cang doi dien den thi mau cang sang.
    def _put(s, m, nx, ny, nz, ramp, sep, th, amb=0.0):
        ramp = R[ramp] if isinstance(ramp, str) else ramp
        L = nx * LIGHT[0] + ny * LIGHT[1] + nz * LIGHT[2] + amb
        n = len(ramp)
        th = th or ([0.12, 0.52, 0.9] if n == 4 else list(np.linspace(0.15, 0.9, n - 1)))
        idx = np.zeros(L.shape, int)
        for t in th:
            idx += L > t
        idx = np.clip(idx, 0, n - 1)
        cols = np.array([rgb(c) for c in ramp], np.uint8)
        if sep:
            o = s._grow(m) & ~m & (s.a[..., 3] > 0)
            s.a[o, :3] = rgb(sep if isinstance(sep, str) else ramp[0])
        s.a[m, :3] = cols[idx[m]]
        s.a[m, 3] = 255
        return m

    @staticmethod
    def _grow(m):
        g = m.copy()
        g[1:] |= m[:-1]
        g[:-1] |= m[1:]
        g[:, 1:] |= m[:, :-1]
        g[:, :-1] |= m[:, 1:]
        return g

    def ell(s, cx, cy, rx, ry, ramp, ang=0, sep=True, th=None, clip=None, amb=0.0):
        t = math.radians(ang)
        dx, dy = s.xx - cx, s.yy - cy
        u, v = (dx * math.cos(t) + dy * math.sin(t)) / rx, (-dx * math.sin(t) + dy * math.cos(t)) / ry
        d = u * u + v * v
        m = d <= 1.0
        if clip is not None:
            m &= clip(s.xx, s.yy)
        nx = u * math.cos(t) - v * math.sin(t)
        ny = u * math.sin(t) + v * math.cos(t)
        return s._put(m, nx, ny, np.sqrt(np.clip(1 - d, 0, 1)), ramp, sep, th, amb)

    def cap(s, x0, y0, x1, y1, r0, r1, ramp, sep=True, th=None, amb=0.0):
        dx, dy = x1 - x0, y1 - y0
        L2 = dx * dx + dy * dy or 1e-6
        t = np.clip(((s.xx - x0) * dx + (s.yy - y0) * dy) / L2, 0, 1)
        r = r0 + (r1 - r0) * t
        ex, ey = s.xx - (x0 + dx * t), s.yy - (y0 + dy * t)
        d = np.hypot(ex, ey)
        q = np.clip(d / r, 0, 1)
        return s._put(d <= r, ex / r, ey / r, np.sqrt(1 - q * q), ramp, sep, th, amb)

    def mask(s, pts):
        im = Image.new('L', (s.w * 4, s.h * 4))
        ImageDraw.Draw(im).polygon([((x + 0.5) * 4, (y + 0.5) * 4) for x, y in pts], fill=255)
        return np.asarray(im.resize((s.w, s.h), Image.BOX)) > 118

    def poly(s, pts, ramp, rnd=3.0, sep=True, th=None, amb=0.0):
        """da giac phong: do cao = khoang cach toi mep (cat o rnd)"""
        m = s.mask(pts)
        d = np.zeros(m.shape)
        cur = m.copy()
        for _ in range(int(rnd) + 1):
            d += cur
            e = ~s._grow(~cur)
            cur = cur & e
        d = np.minimum(d, rnd)
        for _ in range(2):
            p = np.pad(d, 1, mode='edge')
            d = (p[1:-1, 1:-1] * 2 + p[:-2, 1:-1] + p[2:, 1:-1] + p[1:-1, :-2] + p[1:-1, 2:]) / 6
        gy, gx = np.gradient(d)
        n = np.sqrt(gx * gx + gy * gy + 0.45)
        return s._put(m, -gx / n, -gy / n, 0.67 / n, ramp, sep, th, amb)

    def flat(s, pts, col, sep=None):
        m = s.mask(pts)
        if sep:
            o = s._grow(m) & ~m & (s.a[..., 3] > 0)
            s.a[o, :3] = rgb(sep)
        s.a[m, :3] = rgb(col)
        s.a[m, 3] = 255
        return m

    def px(s, pts, col):
        for x, y in pts:
            x, y = int(round(x)), int(round(y))
            if 0 <= x < s.w and 0 <= y < s.h:
                s.a[y, x] = (*rgb(col), 255)

    def line(s, x0, y0, x1, y1, col, only=False):
        n = int(max(abs(x1 - x0), abs(y1 - y0), 1))
        for i in range(n + 1):
            x, y = int(round(x0 + (x1 - x0) * i / n)), int(round(y0 + (y1 - y0) * i / n))
            if 0 <= x < s.w and 0 <= y < s.h and (not only or s.a[y, x, 3]):
                s.a[y, x] = (*rgb(col), 255)

    def art(s, x, y, rows, pal):
        for j, r in enumerate(rows):
            for i, ch in enumerate(r):
                if ch in pal and 0 <= x + i < s.w and 0 <= y + j < s.h:
                    s.a[y + j, x + i] = (*rgb(pal[ch]), 255)

    def outline(s, col=K):
        m = s.a[..., 3] > 0
        o = s._grow(m) & ~m
        s.a[o] = (*rgb(col), 255)
        return s

    def img(s):
        return Image.fromarray(s.a, 'RGBA')

    def paste(s, im, x=0, y=0):
        b = s.img()
        if x >= 0 and y >= 0:
            b.alpha_composite(im, (int(x), int(y)))
        else:
            b.paste(im, (int(x), int(y)), im)
        s.a = np.array(b)


def strip(frames):
    w, h = frames[0].size
    o = Image.new('RGBA', (w * len(frames), h))
    for i, f in enumerate(frames):
        o.paste(f, (i * w, 0))
    return o


def tilt(im, ang, dy=0, sx=1.0, sy=1.0, pivot=None):
    """xoay/ep quanh chan, nearest, giu mau goc"""
    w, h = im.size
    px, py = pivot or (w / 2, h * 0.82)
    t = math.radians(ang)
    a, b = math.cos(t) / sx, math.sin(t) / sx
    c, d = -math.sin(t) / sy, math.cos(t) / sy
    return im.transform(
        (w, h), Image.AFFINE, (a, b, px - a * px - b * (py + dy), c, d, py - c * px - d * (py + dy)), Image.NEAREST
    )


def dissolve(im, k, seed=1):
    a = np.array(im)
    rnd = (
        np.random.RandomState(seed)
        .rand(a.shape[0] // 2 + 1, a.shape[1] // 2 + 1)
        .repeat(2, 0)
        .repeat(2, 1)[: a.shape[0], : a.shape[1]]
    )
    yy = np.linspace(0, 1, a.shape[0])[:, None]
    a[(rnd * 0.75 + yy * 0.25) < k] = 0
    return Image.fromarray(a, 'RGBA')


def silhouette(im, col):
    a = np.array(im)
    m = a[..., 3] > 0
    a[m, :3] = rgb(col)
    return Image.fromarray(a, 'RGBA')
