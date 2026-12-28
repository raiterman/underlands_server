"""Trees, saplings, fruit and the things that lie on the ground, 32 x 32 and with the same dark line as the blocks. Used by tools/sheet_blocks.py."""
import numpy as np, colorsys
INK = np.array([24, 18, 38])
Y, X = np.mgrid[0:32, 0:32]
def edge(on): p = np.pad(on, 1); return (p[:-2, 1:-1]|p[2:, 1:-1]|p[1:-1, :-2]|p[1:-1, 2:])&~on
def tones(s):                # dark, middle and light colour of a seed
    q = s[s[..., 3] > 200][:, :3].astype(float); q = q[q.sum(1) > 90]; L = q.sum(1); o = np.argsort(L); n = len(o); return [q[o[:n//3]].mean(0), q[o[n//3:2*n//3]].mean(0), q[o[2*n//3:]].mean(0)]
LEAF = [np.array(c, float) for c in ((22, 74, 52), (38, 118, 54), (74, 168, 56), (138, 214, 78))]
SHAPES = [   # clumps of leaves: x, y, radius, back to front
  [(9, 14, 6.4), (23, 14, 6.4), (16, 8, 7), (6.6, 16.5, 4.4), (25.4, 16.5, 4.4), (12, 16.5, 5.4), (20, 16.8, 5.4), (16, 12.5, 6)],
  [(16, 6.5, 5.2), (10, 11, 5.8), (22, 11, 5.8), (7.4, 16.6, 5), (24.6, 16.6, 5), (16, 17, 6.2), (16, 11.5, 5.6)],
  [(8, 11.5, 6.2), (24, 11.5, 6.2), (13, 7.4, 5.8), (20, 7.8, 6), (16, 14.5, 6.6), (6.4, 16, 4.2), (25.6, 15.6, 4.2)]]
SPOTS = [[(9, 14), (22, 13), (16, 7), (15, 18), (25, 19)], [(16, 6), (9, 13), (23, 13), (12, 19), (21, 19)], [(8, 11), (23, 10), (15, 7), (12, 17), (21, 17)]]
def crown(o, clumps, pal, seed):
    g = np.random.default_rng(seed); on = np.zeros((32, 32), bool)
    for n, (cx, cy, r) in enumerate(clumps):
        dx, dy = X-cx, Y-cy; a = np.arctan2(dy, dx); d = np.hypot(dx, dy); e = r+.55*np.sin(a*7+n*2.1); m = d < e; l = (-dx*.5-dy*.95)/r+g.uniform(-.16, .16, (32, 32)); k = np.digitize(l, [-.5, .12, .72]); k = np.where((d > e-1.15)&(dy > -r*.25), 0, k)
        o[m, :3] = np.array(pal)[k[m]]; on |= m
    o[on, 3] = 255; return on
def trunk(o, x0, x1, y0):
    w = x1-x0
    for y in range(y0, 31):
        f = 1 if y > 28 else 0
        for x in range(x0-f, x1+f):
            u = (x-x0)/max(1, w-1); c = (178, 112, 62) if u < .3 else (132, 78, 44) if u < .75 else (92, 50, 36); o[y, x] = (*(np.array(c)*(.8 if (y*3+x*5)%7 == 0 else 1)).astype(int), 255)
def lined(o): e = edge(o[..., 3] > 0); o[e] = (*INK, 255); return o
def fruit(o, x, y, t):
    D, M, L = t; B = ['.ooo.', 'ooooo', 'ooooo', 'ooooo', '.ooo.']; m = np.zeros((32, 32), bool)
    for j in range(5):
        for i in range(5):
            if B[j][i] == 'o': m[y-2+j, x-2+i] = True
    o[edge(m)] = (*INK, 255)
    for j in range(5):
        for i in range(5):
            if B[j][i] == 'o': c = D if j == 4 or i == 4 or (j == 3 and i == 3) else np.minimum(255, L*1.12+18) if (i, j) in ((1, 1), (1, 0), (0, 1)) else M; o[y-2+j, x-2+i, :3] = np.clip(c, 0, 255)
    o[y-1, x-1, :3] = (255, 255, 255); o[y-3, x, :3] = (92, 50, 36); o[y-3, x+1, :3] = LEAF[3]; o[y-3, x+1, 3] = o[y-3, x, 3] = 255
def trees(ALL):
    q = {}
    for name in sorted({n.split('_')[1] for n in ALL if n.startswith('tree_')}):
        key = 'seed_'+(str(301+int(name[1:])*5) if name[0] == 'f' else name); s = ALL.get(key); i = sum(map(ord, name)); yield_ = tones(s) if s is not None else [np.array(c, float) for c in ((150, 30, 40), (220, 50, 60), (255, 130, 120))]
        h, sat, v = colorsys.rgb_to_hsv(*(yield_[1]/255)); tint = np.array(colorsys.hsv_to_rgb(h, min(1, sat), .75))*255; pal = [c*(1-.16*sat)+tint*.16*sat*(.5+.25*n) for n, c in enumerate(LEAF)]; sh = i%3
        new = lambda: np.zeros((32, 32, 4), np.uint8)
        a = new(); a[27:31, 15] = a[27:31, 16] = (*LEAF[2].astype(int), 255); a[25:27, 12:15] = (*LEAF[3].astype(int), 255); a[24:26, 17:20] = (*LEAF[3].astype(int), 255); a[27, 14] = a[26, 17] = (*LEAF[2].astype(int), 255); q[f'tree_{name}_0'] = lined(a)
        b = new(); trunk(b, 15, 17, 24); crown(b, [(12, 22, 4), (20, 22, 4), (16, 19, 4.6)], pal, i); q[f'tree_{name}_1'] = lined(b)
        c = new(); trunk(c, 14, 18, 20); crown(c, [(10, 17, 5), (22, 17, 5), (16, 12, 5.8), (16, 18, 5)], pal, i); q[f'tree_{name}_2'] = lined(c)
        full = new(); trunk(full, 13, 19, 18); crown(full, SHAPES[sh], pal, i); full = lined(full); q[f'tree_{name}_3'] = full
        for n in range(2, 6):
            r = full.copy()
            for x, y in SPOTS[sh][:n]: fruit(r, x, y, yield_)
            q[f'ripe_{name}_{n}'] = r
    return q
def inked(a):                # a picture with a hand-drawn dark line around it, heavier below and to the right
    h, w = a.shape[:2]; o = np.zeros((h+4, w+4, 4), np.uint8); on = np.zeros((h+4, w+4), bool); on[2:-2, 2:-2] = a[..., 3] > 0; p = np.pad(on, 1); ring = np.zeros_like(on)
    for dy, dx in ((0, 1), (0, -1), (1, 0), (-1, 0), (1, 1)): ring |= p[1-dy:h+5-dy, 1-dx:w+5-dx]
    low = np.pad(ring, 1); ring |= low[:-2, 1:-1]&p[:-2, 1:-1]; p2 = np.pad(ring, 1); ring |= p2[:-2, 1:-1]&(np.arange(h+4)[:, None] > h*.5)
    o[ring] = (*INK, 255); i = o[2:-2, 2:-2]; m = a[..., 3] > 0; i[m] = a[m]; i[..., 3][m] = 255; return o
