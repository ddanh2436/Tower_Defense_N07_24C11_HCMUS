"""Tong hop am thanh (wave, 22050Hz mono 16bit) -> Tower/assets/new/sfx_*.wav"""

import wave

import numpy as np

from pix import OUT

SR = 22050
rs = np.random.RandomState(4)


def t(d):
    return np.arange(int(SR * d)) / SR


def save(n, x, v=0.7):
    x = x / np.abs(x).max() * v
    f = min(200, len(x) // 4)
    x[-f:] *= np.linspace(1, 0, f)
    with wave.open(f'{OUT}/{n}.wav', 'wb') as w:
        w.setnchannels(1)
        w.setsampwidth(2)
        w.setframerate(SR)
        w.writeframes((x * 32767).astype('<i2').tobytes())


def low(x, n):
    return np.convolve(x, np.ones(n) / n, 'same')


q = t(2.6)
save(
    'sfx_bell',
    sum(
        a * np.sin(2 * np.pi * 220 * r * q) * np.exp(-q * d)
        for r, a, d in (
            (0.5, 0.5, 1.1),
            (1, 1, 1.4),
            (1.19, 0.5, 2),
            (1.5, 0.4, 2.6),
            (2, 0.6, 2.4),
            (2.74, 0.35, 4),
            (4.07, 0.2, 6),
        )
    )
    * (1 + 0.15 * np.sin(2 * np.pi * 5 * q)),
    0.85,
)
q = t(0.38)
save(
    'sfx_ice',
    np.sin(2 * np.pi * (1800 - 1900 * q) * q) * np.exp(-q * 11)
    + 0.5 * np.sin(2 * np.pi * 2930 * q) * np.exp(-q * 16)
    + 0.25 * rs.randn(len(q)) * np.exp(-q * 40),
    0.5,
)
q = t(0.3)
save(
    'sfx_zap',
    np.sign(np.sin(2 * np.pi * (120 + 500 * np.exp(-q * 14)) * q)) * np.exp(-q * 12) * 0.6
    + rs.randn(len(q)) * np.exp(-q * 16) * (np.sin(2 * np.pi * 70 * q) > 0),
    0.5,
)
q = t(0.3)
save(
    'sfx_bolt',
    np.sin(2 * np.pi * (90 + 160 * np.exp(-q * 30)) * q) * np.exp(-q * 13)
    + 0.5 * low(rs.randn(len(q)), 5) * np.exp(-q * 24),
    0.7,
)
q = t(0.22)
save(
    'sfx_clang', sum(np.sin(2 * np.pi * f * q) * np.exp(-q * d) for f, d in ((1240, 18), (2210, 24), (3370, 34))), 0.35
)
q = t(0.9)
save(
    'sfx_boom',
    low(rs.randn(len(q)), 14) * np.exp(-q * 5) * 3
    + np.sin(2 * np.pi * (46 + 50 * np.exp(-q * 9)) * q) * np.exp(-q * 4.5),
    0.8,
)

# ---- nang cap tru: bua go vao de roi not chuong di len; cap 3 them mot not va mot vet lap lanh


def mix(d, parts):
    x = np.zeros(int(SR * d))
    for at, y in parts:
        i = int(at * SR)
        n = min(len(y), len(x) - i)
        x[i : i + n] += y[:n]
    return x


def chime(f, d=0.5, k=7):
    q = t(d)
    return sum(
        a * np.sin(2 * np.pi * f * r * q) * np.exp(-q * k * (1 + 0.5 * i))
        for i, (r, a) in enumerate(((1, 1), (2, 0.45), (3.01, 0.2)))
    ) * np.minimum(1, q * 400)


def hammer(d=0.16):
    q = t(d)
    return (
        sum(np.sin(2 * np.pi * f * q) * np.exp(-q * k) for f, k in ((1240, 30), (2210, 38), (3370, 50))) * 0.5
        + rs.randn(len(q)) * np.exp(-q * 120) * 0.5
    )


def glitter(d):
    q = t(d)
    return sum(np.sin(2 * np.pi * f * q + i) * 0.12 for i, f in enumerate((2093, 2637, 3136))) * np.sin(np.pi * q / d) ** 2


NOTE = (523.25, 659.25, 783.99, 1046.5, 1318.5)
UP2 = [(0, hammer()), (0.09, hammer() * 0.7), (0.17, chime(NOTE[0])), (0.24, chime(NOTE[1])), (0.31, chime(NOTE[2], 0.5, 6) * 1.1)]
save('sfx_up2', mix(0.8, UP2), 0.75)
save(
    'sfx_up3',
    mix(1.1, UP2[:4] + [(0.31, chime(NOTE[2])), (0.38, chime(NOTE[3])), (0.46, chime(NOTE[4], 0.62, 4.6) * 1.2), (0.46, chime(NOTE[3], 0.62, 5) * 0.6), (0.46, glitter(0.6))]),
    0.8,
)

# ---- khi tai (map 7, 8)
rs = np.random.RandomState(8)


def thump(d, f0, f1, k, nz=0.4, blur=6, kn=22):
    """cu nen: am tram truot xuong + hoi"""
    q = t(d)
    ph = 2 * np.pi * np.cumsum(f1 + (f0 - f1) * np.exp(-q * 26)) / SR
    return np.sin(ph) * np.exp(-q * k) + nz * 3 * low(rs.randn(len(q)), blur) * np.exp(-q * kn)


shot = thump(0.08, 300, 110, 46, 0.9, 3, 60)
save('sfx_gun', mix(0.2, [(0, shot), (0.053, shot * 0.85), (0.106, shot * 0.7)]), 0.4)
save('sfx_mortar', thump(0.42, 210, 62, 10, 0.8, 16, 14), 0.75)
q = t(0.62)
hiss = rs.randn(len(q))
hiss = low(hiss, 3) - low(hiss, 26)  # bo phan tram: con tieng phut
save('sfx_missile', hiss * (np.minimum(1, q * 30) * np.exp(-q * 5.2)) + thump(0.62, 180, 70, 16, 0.2) * 0.4, 0.5)
save('sfx_blast', thump(0.55, 130, 44, 7, 1.1, 10, 9), 0.75)
q = t(1.2)
one = chime(440, 0.6, 6) + 0.6 * chime(659.25, 0.6, 8)
save('sfx_echo', mix(1.2, [(0.0, one), (0.22, one * 0.5), (0.44, one * 0.26), (0.66, one * 0.13)]), 0.5)
q = t(0.07)
beep = np.sin(2 * np.pi * 1560 * q) * np.minimum(1, q * 300)
save('sfx_lock', mix(0.44, [(0, beep), (0.12, beep), (0.24, np.sin(2 * np.pi * 1960 * t(0.18)) * np.exp(-t(0.18) * 6))]), 0.35)
q = t(0.16)
save('sfx_deny', np.sign(np.sin(2 * np.pi * np.where(q < 0.07, 196, 147) * q)) * np.exp(-q * 14), 0.22)
