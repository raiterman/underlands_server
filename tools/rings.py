"""The Ringmaster's rings and the cloud under the feet. Used by tools/sheet_blocks.py."""
import numpy as np
INK = (24, 18, 38); rgb = lambda c: np.array([c >> 16 & 255, c >> 8 & 255, c & 255])
def edge(o): on = o[..., 3] > 0; p = np.pad(on, 1); e = (p[:-2, 1:-1]|p[2:, 1:-1]|p[1:-1, :-2]|p[1:-1, 2:])&~on; o[e] = (*INK, 255); return o
def ring(band, stones):
    Y, X = np.mgrid[0:16, 0:16]; o = np.zeros((16, 16, 4), np.uint8); d = np.hypot(X-7.5, (Y-9.5)*1.04); on = (d < 5.6)&(d > 3.1); L = (-(X-7.5)-(Y-9.5))/8+(d > 4.6)*.25; k = np.digitize(L, [-.45, .1, .6]); o[on, :3] = np.array([rgb(c) for c in band])[k[on]]; o[on, 3] = 255
    for x, (dark, mid, light) in stones:
        for j, r in enumerate(('.lm.', 'lwmm', 'lmmd', '.md.')):
            for i, c in enumerate(r):
                if c != '.': o[1+j, x+i] = (*rgb({'l': light, 'm': mid, 'd': dark, 'w': 0xffffff}[c]), 255)
    return edge(o)
GOLD = (0x8c4c14, 0xd08c1c, 0xf8c838, 0xfff4a0); SILVER = (0x5c6c94, 0x90a4c8, 0xc8d8f0, 0xffffff); IRON = (0x34344c, 0x5c6078, 0x8c94ac, 0xc4ccdc)
def cloud():
    Y, X = np.mgrid[0:16, 0:40]; o = np.zeros((16, 40, 4), np.uint8)
    for cx, cy, r in ((8, 9, 5.2), (31, 9, 5.2), (15, 8, 6), (24, 8, 6), (20, 9.5, 5.6)):
        m = (np.hypot(X-cx, Y-cy) < r)&(Y > 2); l = (-(X-cx)*.4-(Y-cy))/r; o[m, :3] = np.array([rgb(0x9cc4ec), rgb(0xd8ecfc), rgb(0xffffff)])[np.digitize(l, [-.5, 0])[m]]; o[m, 3] = 255
    return edge(o)
def rings():
    return {'gear_808': ring(SILVER, [(6, (0x3c84d0, 0x74bcf8, 0xd0f0ff))]), 'gear_809': ring(GOLD, [(3, (0xb02c78, 0xf45cb0, 0xffb8e0)), (9, (0x3c4cc8, 0x6c8cff, 0xc0d0ff))]), 'gear_810': ring(SILVER, [(6, (0x1c9474, 0x4cdcac, 0xc8ffe8))]),
            'gear_811': ring(GOLD, [(6, (0x1c8430, 0x44d050, 0xb8ffa0))]), 'gear_812': ring(IRON, [(6, (0x981c28, 0xf04038, 0xffa888))]), 'fx_cloud': cloud()}
