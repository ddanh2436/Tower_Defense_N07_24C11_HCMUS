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
