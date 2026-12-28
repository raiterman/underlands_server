"""The day sky, the logo and the app icon, all drawn here:  python3 tools/make_art.py   (needs Pillow and numpy)
Writes cpp/assets/sky.bmp + sky.txt (parallax layers, sun, clouds, logo), cpp/assets/icon.bmp, icon.png and logo.png"""
import os, struct
import numpy as np
from PIL import Image, ImageDraw
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'); A = R+'/cpp/assets/'
rgb = lambda h, a=255: (int(h[1:3], 16), int(h[3:5], 16), int(h[5:7], 16), a)
rng = np.random.default_rng(7)

# ---------- parallax layers, seamless from side to side ----------
def waves(w, parts): x = np.arange(w)*2*np.pi/w; return sum(a*np.sin(x*n+p) for n, a, p in parts)
def ridge(w, n, lo, hi, rough, seed):      # jagged skyline by midpoint displacement
    g = np.random.default_rng(seed); p = g.uniform(lo, hi, n); p[::2] = g.uniform(lo+(hi-lo)*.6, hi, len(p[::2])); p[1::2] = g.uniform(lo, lo+(hi-lo)*.35, len(p[1::2])); amp = rough
    while len(p) < w: m = (p+np.roll(p, -1))/2+g.uniform(-amp, amp, len(p)); q = np.empty(len(p)*2); q[::2] = p; q[1::2] = m; p = q; amp *= .55
    return p[np.linspace(0, len(p), w, endpoint=False).astype(int)]
def rim(px, col, below=True):      # a dark line along the edge of a picture, softer the farther away it is
    on = px[:, :, 3] > 0; q = np.roll(on, 1, 1)|np.roll(on, -1, 1); u = np.zeros_like(on); u[:-1] = on[1:]; d = np.zeros_like(on); d[1:] = on[:-1]; e = (q|u|(d if below else False))&~on; px[e] = rgb(col); return px
def mountains(w, h, peaks, pal, haze, line, seed, snow=None):       # rocky faces: the left one in the sun, the right one in shade, broken into facets like the stone blocks
    g = np.random.default_rng(seed); Y, X = np.mgrid[0:h, 0:w]; px = np.zeros((h, w, 4), np.uint8); jag = waves(w, [(31, 1.6, .3), (53, 1.2, 2), (97, 1, 1)])
    cx = g.uniform(0, w, w*h//210); cy = g.uniform(-10, h+10, len(cx)); val = g.uniform(-1, 1, len(cx)); best = np.full((h, w), 1e9); cell = np.zeros((h, w))
    for x, y, v in zip(cx, cy, val): d = np.abs((X-x+w/2)%w-w/2+(Y-y)*.35)*1.25+np.abs(Y-y)*.6; m = d < best; best[m] = d[m]; cell[m] = v
    for c, top, half in sorted(peaks, key=lambda q: q[1]):
        dx = (X-c+w/2)%w-w/2; y0 = h-top*(1-np.abs(dx)/half)+jag[None]*np.clip(np.abs(dx)/9, 0, 1.6); on = (Y >= y0)&(np.abs(dx) < half); depth = Y-(h-top)
        crest = 5*np.sin(depth/9+c)+3*np.sin(depth/4.3+c*2)+depth*.10; lit = np.where(dx < crest, .55, -.55)+cell*.62; k = np.digitize(lit, [-.75, -.2, .45, 1.0]); col = np.array([rgb(q) for q in pal], float)[k]
        if snow: cap = depth < top*.36+cell*9+6*np.sin(X*.55)*(np.abs(dx) > 3); col = np.where(cap[..., None], np.array([rgb(q) for q in snow], float)[np.digitize(lit, [-.35, .3])], col)
        t = np.round(np.clip((Y/h-.45)*1.5, 0, .75)*8)/8; col = col*(1-t[..., None])+np.array(rgb(haze))*t[..., None]; col[..., 3] = 255
        e = on&((Y < y0+1.2)|(np.abs(dx) > half-1.2)); col[e] = rgb(line); px[on] = col[on].astype(np.uint8)
    return Image.fromarray(px)
def leafy(w, h, base, bumps, pal, trunk, seed, low):       # rows of round tree crowns with lit tops
    g = np.random.default_rng(seed); im = Image.new('RGBA', (w, h)); px = np.zeros((h, w, 4), np.uint8); Y, X = np.mgrid[0:h, 0:w]
    for row in range(4):
        n = bumps; xs = (np.arange(n)+g.uniform(-.3, .3, n)+row*.5)*w/n; g.shuffle(xs)
        for cx in xs:
            r = g.uniform(.75, 1.25)*w/n*.78; cy = h-base[int(cx)%w]+r*.8+row*r*.75; dx = (X-cx+w/2)%w-w/2; dy = Y-cy
            edge = r*(1+.09*np.sin(np.arctan2(dy, dx)*9+cx)); d = np.hypot(dx, dy*1.08); on = d < edge; l = (-dx*.55-dy)/r+((X*7+Y*5+X*Y)%5-2)*.07; k = np.clip(np.digitize(l, [-.35, .15, .55])-0, 0, 3); k = np.clip(k-(row > 1), 0, 3)
            c = np.array([rgb(q) for q in pal], np.uint8)[k]; px[on] = c[on]; rim = on & (d > edge-1.4) & (dy < r*.2); px[rim] = rgb(pal[1])
    top = np.argmax(px[:, :, 3] > 0, 0); body = (Y > top) & (px[:, :, 3] == 0); px[body] = rgb(low)
    fade = np.clip((Y-h*.55)/(h*.4), 0, 1); fade = np.round(fade*6)/6; on = px[:, :, 3] > 0; f = (fade[..., None]*np.array(rgb(low))+(1-fade[..., None])*px); f[..., 3] = 255; px[on] = f[on].astype(np.uint8); return Image.fromarray(px)
def hills(w, h, top, pal, seed):
    g = np.random.default_rng(seed); Y, X = np.mgrid[0:h, 0:w]; d = Y-(h-top); px = np.zeros((h, w, 4), np.uint8); slope = np.roll(top, -4)-np.roll(top, 4)
    k = np.where(d < 2, 0, np.where(d < 6+2*np.sin(X*.8), 1, np.where(slope[X] > 0, 2, 3))); px[...] = np.array([rgb(q) for q in pal], np.uint8)[np.clip(k, 0, 3)]; stripe = (np.sin(X*2*np.pi*6/w+d*.09) > .93) & (d > 10); px[stripe] = rgb(pal[1])
    # little pines and a few sheepish white flowers
    for _ in range(46):
        x = int(g.integers(0, w)); y = int(h-top[x]+g.integers(2, 46)); s = int(g.integers(7, 14))
        for j in range(s):
            for i in range(-(j%4+j//3), j%4+j//3+1): yy = y-s+j; xx = (x+i)%w; px[yy, xx] = rgb('#5ab84c' if i < -1 and j%4 else '#2c7c3c' if i > 1 else '#3c9844') if 0 <= yy < h else px[yy%h, xx]
        for j in range(2):
            if y+j < h: px[y+j, x] = rgb('#6c4a2c')
    px[d < 0] = np.where((px[d < 0] == np.array(rgb(pal[2]))).all(-1, keepdims=True) | (px[d < 0] == np.array(rgb(pal[3]))).all(-1, keepdims=True) | (px[d < 0] == np.array(rgb(pal[0]))).all(-1, keepdims=True), 0, px[d < 0]); return Image.fromarray(px)
def cloud(w, h, seed):
    g = np.random.default_rng(seed); Y, X = np.mgrid[0:h, 0:w]; on = np.zeros((h, w), bool); px = np.zeros((h, w, 4), np.uint8); n = max(4, w//15); base = h-4
    puffs = [(w*(.13+.74*(i+.5)/n), h*(.17+.17*np.sin(np.pi*(i+.5)/n))*g.uniform(.85, 1.12)) for i in range(n)]
    for lift in (0, 1):
        for cx, r in puffs:
            cy = base-r*(.75 if not lift else 1.35)*(1 if not lift else np.sin(np.pi*cx/w)**.7+.1); cy = max(cy, r+2); m = (np.hypot(X-cx, Y-cy) < r)&(Y < base); l = (-(X-cx)*.45-(Y-cy))/r; k = np.digitize(l, [-.55, -.05]); px[m] = np.array([rgb(q) for q in ('#b4d4f0', '#dceefc', '#ffffff')], np.uint8)[k[m]]; on |= m
    foot = on&(Y >= base-3); px[foot] = rgb('#94bce4'); return Image.fromarray(rim(px, '#5c8cc8'))
def isle(w, h, seed):       # a small floating island: grass, earth, a tree
    g = np.random.default_rng(seed); Y, X = np.mgrid[0:h, 0:w]; px = np.zeros((h, w, 4), np.uint8); c = w/2; t = int(h*.42); u = np.abs(X-c)/(w*.44); low = t+(h-t-3)*(1-u**1.4)+2.5*np.sin(X*.9+seed)+1.5*np.sin(X*.37)
    m = (Y >= t)&(Y < low)&(u < 1); lit = (c-X)/w+np.sin(X*.8+Y*.5)*.18-np.sin(Y*.7)*.14; px[m] = np.array([rgb(q) for q in ('#7c5c7c', '#a07888', '#c49c94')], np.uint8)[np.digitize(lit, [-.14, .2])][m]
    gr = (Y >= t-2)&(Y < t+3+1.6*np.sin(X*1.7))&(u < 1.03); px[gr] = rgb('#6cc070'); px[gr&(Y < t)] = rgb('#b0ec8c')
    x = int(c-w*.12); px[t-7:t-2, x-1:x+1] = rgb('#8c6470')
    for dx, dy, r in ((-4, -10, 5), (4, -10, 5), (0, -14, 5.4)): d = np.hypot(X-x-dx, Y-t-dy); m = d < r; l = (-(X-x-dx)*.5-(Y-t-dy))/r; px[m] = np.array([rgb(q) for q in ('#4c9c74', '#6cbc78', '#a4e08c')], np.uint8)[np.digitize(l, [-.3, .4])][m]
    return Image.fromarray(rim(px, '#4c6ca0'))
def sun(n=112):
    Y, X = np.mgrid[0:n, 0:n]-(n-1)/2; d = np.hypot(X, Y); a = np.arctan2(Y, X); px = np.zeros((n, n, 4), np.uint8)
    for r, al in ((55, 26), (47, 34), (39, 48)): px[d < r] = (255, 244, 190, al)
    ray = lambda o: (np.cos(a*10) > .42-o*.2)&(d < np.where(np.cos(a*5) > 0, 40, 34)+o)&(d > 27-o); px[ray(1.2)] = rgb('#d87818'); px[ray(0)] = rgb('#ffdc58'); px[d < 25] = rgb('#c86414')
    for r, o, c in ((23.4, 0, '#ffb428'), (21.5, 1.4, '#ffd23c'), (17, 3.4, '#ffe668')): px[(d < 23.4)&(np.hypot(X+o, Y+o) < r)] = rgb(c)
    px[np.hypot(X+9, Y+9) < 5.4] = rgb('#fffbd8'); return Image.fromarray(px)

W = 1024
far = mountains(W, 190, [(70, 150, 120), (190, 118, 96), (300, 172, 140), (440, 126, 108), (560, 183, 150), (700, 134, 110), (820, 164, 132), (950, 120, 104)], ['#6880bc', '#7c98d0', '#98b4e4', '#b4ccf0', '#cce0f8'], '#cfe8f8', '#5470ac', 3, ('#a8c4ec', '#dcecfc', '#ffffff'))
near = mountains(W, 140, [(20, 96, 92), (130, 128, 104), (245, 90, 88), (350, 112, 96), (470, 134, 110), (590, 94, 90), (700, 122, 100), (810, 88, 88), (910, 130, 106)], ['#386c80', '#48847e', '#60a088', '#80bc90', '#a4d49c'], '#b4e0d0', '#2c586c', 12)
Y, X = np.mgrid[0:120, 0:W]; top = 74+waves(W, [(2, 13, .4), (3, 9, 2.1), (7, 4, 1), (13, 1.5, 0)]); d = Y-(120-top); g = np.random.default_rng(5); px = np.zeros((120, W, 4), np.uint8)
clump = np.sin(X*2*np.pi*23/W+d*.16)+np.sin(X*2*np.pi*9/W-d*.21+1)+.6*np.sin(X*2*np.pi*41/W+d*.4); px[...] = np.array([rgb(q) for q in ('#3c9454', '#50ac50', '#68c050')], np.uint8)[np.digitize(clump, [-1, .9])]; px[(d >= 0)&(d < 7+2.4*np.sin(X*2*np.pi*120/W)+1.6*np.sin(X*2*np.pi*71/W))] = rgb('#84d44c'); px[(d >= 0)&(d < 3+1.2*np.sin(X*2*np.pi*150/W))] = rgb('#b8f060')
for _ in range(80):
    x, y = int(g.integers(0, W)), int(g.integers(20, 118))
    if y > 126-top[x]: px[y, x] = px[y, (x+1)%W] = rgb('#a0e070' if _%3 else '#fff4b0')
px[d < 0] = 0
pines = sorted([(int(120-top[x]+g.integers(1, 30)), int(x), int(g.integers(13, 24))) for x in g.integers(0, W, 54)])
for y, x, s in pines:       # layered pines, lit from the left
    layer = np.zeros_like(px)
    for j in range(s):
        r = j%6*.62+j/s*3.6
        for i in range(-int(r), int(r)+1):
            if 0 <= y-s+j < 120: layer[y-s+j, (x+i)%W] = rgb('#54b45c' if i < -r*.2 else '#38945c' if i < r*.45 else '#286c50')
    for j in range(3):
        if y+j < 120: layer[y+j, x] = layer[y+j, (x+1)%W] = rgb('#7c5038')
    rim(layer, '#1c5048'); m = layer[:, :, 3] > 0; px[m] = layer[m]
hill = Image.fromarray(rim(px, '#1c6048', False))
wood = leafy(W, 170, 100+waves(W, [(3, 9, 1), (5, 6, 2.6), (11, 3, 0)]), 26, ['#184c40', '#247048', '#40984c', '#78c854'], '#5c4028', 9, '#143c38'); wood = Image.fromarray(rim(np.array(wood), '#0c2c30', False))

# ---------- the bonked planet ----------
def px_text(im, dx, dy, rows, pal):
    for j, r in enumerate(rows):
        for i, c in enumerate(r):
            if c in pal and 0 <= dx+i < im.width and 0 <= dy+j < im.height: im.putpixel((dx+i, dy+j), rgb(pal[c]))
STAR = ['...o...', '..oyo..', 'oooyooo', 'oywyyyo', '.oyyyo.', '.oyoyo.', 'oyo.oyo', 'oo...oo']; SP = {'o':'#8a4a00', 'y':'#ffd83c', 'w':'#fffbd8'}
def planet(r, stars=True):
    n = r*2+30; c = n/2-.5; cy = c+7; Y, X = np.mgrid[0:n, 0:n].astype(float); x, y = (X-c)/r, (Y-cy)/r; d = np.hypot(x, y); px = np.zeros((n, n, 4), np.uint8)
    lump = np.hypot((X-c-r*.12)/(r*.36), (Y-cy+r*.98)/(r*.42)); body = d < 1
    L = -x*.6-y*.7+.25; dirt = np.array([rgb(q) for q in ('#6a3a1c', '#8e5428', '#b06e36', '#cc8a4a')], np.uint8); k = np.digitize(L, [-.45, .05, .7]); px[body] = dirt[k][body]
    for a, b, q in ((-.55, .5, .12), (.15, .78, .1), (.62, .42, .13), (-.2, .3, .07), (.42, .12, .07)): m = np.hypot(x-a, (y-b)*1.4) < q; px[m & body] = rgb('#e0a868'); m2 = np.hypot(x-a-.02, (y-b-.05)*1.4) < q*.8; px[m & ~m2 & body] = rgb('#f4c88c')
    drip = -.3+.1*np.sin(x*9+1)+.08*np.sin(x*17); grass = body & (y < drip); g = np.array([rgb(q) for q in ('#2f8a34', '#44b03c', '#6cd848', '#a4f468')], np.uint8); px[grass] = g[np.digitize(L, [.1, .5, 1.0])][grass]; px[body & ~grass & (y < drip+.07)] = rgb('#4a2812')
    # the lump, with a plaster on it
    m = (lump < 1) & ~((d < 1) & (y > -.82)); px[m] = rgb('#f07888'); px[m & (np.hypot((X-c-r*.04)/(r*.22), (Y-cy+r*1.1)/(r*.24)) < 1)] = rgb('#ffb0b4')
    body |= m; o = np.zeros_like(body)
    for i, j in ((1,0),(-1,0),(0,1),(0,-1),(1,1),(-1,1),(1,-1),(-1,-1),(2,0),(-2,0),(0,2),(0,-2)): o |= np.roll(np.roll(body, i, 1), j, 0)
    px[o & ~body] = rgb('#2a1408'); im = Image.fromarray(px); D = ImageDraw.Draw(im); bx, by = int(c+r*.14), int(cy-r*1.12); w = max(3, r//6)
    for s in (1, -1): D.line((bx-w, by-s*w//2, bx+w, by+s*w//2), fill=rgb('#fff0d0'), width=max(2, r//12))
    # one eye spins, the other is a cross; the tongue hangs out
    e = max(5, int(r*.27)); ex, ey = int(c-r*.36), int(cy+r*.12); D.ellipse((ex-e, ey-e, ex+e, ey+e), fill=rgb('#ffffff'), outline=rgb('#2a1408'))
    for t in np.linspace(0, 1, 160): a = t*2*np.pi*2.1; q = t*(e-2); D.point((round(ex+np.cos(a)*q), round(ey+np.sin(a)*q)), fill=rgb('#2a1408'))
    ex = int(c+r*.4); q = max(3, int(r*.18)); lw = max(2, r//11)
    for s in (1, -1): D.line((ex-q, ey-s*q, ex+q, ey+s*q), fill=rgb('#2a1408'), width=lw)
    mx, my, mw = int(c+r*.02), int(cy+r*.56), int(r*.3); D.ellipse((mx-mw, my-mw//2-1, mx+mw, my+mw//2+1), fill=rgb('#4a1010')); D.rectangle((mx, my, mx+mw//2+1, my+mw-1), fill=rgb('#ff6880')); D.line((mx-mw//2, my-mw//2+1, mx+mw//2, my-mw//2+1), fill=rgb('#ffffff'))
    if stars:
        for a in (200, 268, 338): px_text(im, int(c+np.cos(np.radians(a))*r*1.02)-3, int(cy-r*.86+np.sin(np.radians(a))*r*.36)-3, STAR, SP)
    return im
# ---------- letters ----------
def glyph(ch, s):
    k = 8; im = Image.new('L', (60*k, 56*k)); D = ImageDraw.Draw(im); q = lambda *v: [i*k for i in v]; box = lambda *v: D.rectangle(q(*v), fill=255); rnd = lambda x, y, X, Y, r, f=255: D.rounded_rectangle(q(x, y, X, Y), r*k, fill=f); poly = lambda *v: D.polygon(q(*v), fill=255); w = 42
    if ch == 'B': rnd(0,0,38,28,11); rnd(0,21,42,48,12); box(0,0,14,48); rnd(14,10,25,17,3,0); rnd(14,30,28,38,3,0)
    if ch == 'N': box(0,0,14,48); box(30,0,44,48); poly(0,0,15,0,44,48,29,48); w = 44
    if ch == 'K': box(0,0,14,48); poly(9,24,27,0,44,0,22,30); poly(14,19,24,17,45,48,28,48,12,28); w = 45
    if ch == 'W': poly(0,0,14,0,20,28,27,8,35,8,42,28,48,0,62,0,49,48,37,48,31,29,25,48,13,48) if 0 else [poly(0,0,14,0,19,29,24,48,11,48), poly(22,10,34,10,24,48,13,48), poly(22,10,34,10,43,48,32,48), poly(42,0,56,0,45,48,32,48,37,29)]; w = 56
    if ch == 'O': rnd(0,0,44,48,16); rnd(14,13,30,35,7,0); w = 44
    if ch == 'R': rnd(0,0,40,30,12); box(0,0,14,48); rnd(14,10,26,19,4,0); poly(13,27,27,27,43,48,26,48); w = 43
    if ch == 'L': box(0,0,14,48); box(0,35,34,48); w = 34
    if ch == 'D': rnd(0,0,43,48,17); box(0,0,16,48); rnd(14,12,29,36,8,0); w = 43
    if ch == 'S': rnd(0,0,39,28,12); rnd(0,20,39,48,12); D.rectangle(q(13,10,40,19), fill=0); D.rectangle(q(-1,29,26,38), fill=0); box(20,20,27,28); w = 39
    im = im.crop((0, 0, w*k+k, 49*k)); return im, w*s
def word(text, s, tilt, cols, gap, deep, planet_at=None):
    parts = []; x = 0
    for i, ch in enumerate(text):
        if ch == '*': p = planet_at; parts.append((p, x, 0, None)); x += p.width-30+gap+2; continue
        g, w = glyph(ch, s); g = g.rotate(tilt[i], Image.BICUBIC, expand=True); g = g.resize((max(1, round(g.width*s/8)), max(1, round(g.height*s/8))), Image.LANCZOS).point(lambda v: 255 if v > 127 else 0); parts.append((g, x, [0, -2, 1, -1, 2, 0][i%6] if s > .6 else 0, cols)); x += g.width+gap
    H = int(49*s)+34+deep; im = Image.new('RGBA', (int(x)+34, H+14)); base = 20
    masks = []
    for g, gx, gy, c in parts:
        if c is None: continue
        m = Image.new('L', im.size); m.paste(g, (int(gx)+12, base+gy+int(49*s-g.height)//2)); masks.append((np.array(m) > 0, c))
    a = np.array(im); allm = np.zeros(a.shape[:2], bool)
    for m, c in masks:
        ext = m.copy()
        for d in range(1, deep+1): ext |= np.roll(m, d, 0)
        o = ext.copy()
        for i in range(-2, 3):
            for j in range(-2, 3):
                if i*i+j*j < 6: o |= np.roll(np.roll(ext, i, 1), j, 0)
        a[o & ~allm] = rgb('#1c1030'); ys = np.where(m.any(1))[0]; t = (np.arange(a.shape[0])-ys[0])/max(1, ys[-1]-ys[0]); a[ext & ~m] = rgb(c[4])
        for lo, col in ((-9, c[0]), (.3, c[1]), (.62, c[2])): a[m & (t[:, None] >= lo)] = rgb(col)
        hi = m & ~np.roll(m, 1, 0); hi |= np.roll(hi, 1, 0) & m if s > .6 else hi; a[hi] = rgb(c[3]); lo_ = m & ~np.roll(m, -1, 0); a[lo_] = rgb(c[5]); allm |= o
    im = Image.fromarray(a)
    for g, gx, gy, c in parts:
        if c is None: im.alpha_composite(g, (int(gx)-3, max(0, base+int(49*s)//2-g.height//2-5)))
    return im.crop(im.getbbox())
GOLD = ['#ffe85c', '#ffc82c', '#ff9c20', '#fffce0', '#a8420c', '#e06c10']; SKY = ['#ffffff', '#dcf4ff', '#a4dcff', '#ffffff', '#2458a8', '#78b4ec']
bonk = word('B*NK', 1.0, [6, 0, -4, 5], GOLD, 3, 6, planet(25)); worlds = word('WORLDS', .56, [3, -2, 2, -3, 2, -3], SKY, 3, 4)
logo = Image.new('RGBA', (max(bonk.width, worlds.width)+4, bonk.height+worlds.height-6)); logo.alpha_composite(bonk, ((logo.width-bonk.width)//2, 0)); logo.alpha_composite(worlds, ((logo.width-worlds.width)//2+4, bonk.height-8)); logo = logo.crop(logo.getbbox())
logo.resize((logo.width*6, logo.height*6), 0).save(R+'/logo.png')

# ---------- icon: a fist comes down on the planet ----------
n = 64; Y, X = np.mgrid[0:n, 0:n]; a = np.arctan2(Y-24, X-34); px = np.zeros((n, n, 4), np.uint8); px[...] = rgb('#38b0f4'); px[np.cos(a*9+.3) > 0] = rgb('#5cc8ff'); d = np.hypot(X-34, Y-22); 
for r, c in ((25, '#a8e8ff'),): px[(d < r+3*np.cos(a*9+.3))] = rgb(c)
burst = d < np.where(np.cos(a*7) > .1, 21, 13); px[burst] = rgb('#ffffff'); burst = d < np.where(np.cos(a*7) > .1, 18, 10); px[burst] = rgb('#ffe44c')
icon = Image.fromarray(px); p = planet(20, False); p = p.crop(p.getbbox()); icon.alpha_composite(p, (32-p.width//2, 61-p.height))
FIST = ['......oooooooooooo......', '.....orrrrrrrrrrrro.....', '.....orRRrrrrrrrddo.....', '.....owwwwwwwwwwwwo.....', '....oowwwwwwwwwwwwoo....', '...osssssssssssssssso...', '..ossSSssSSssSSssSSsso..', '..osSSssoSSssoSSssoSdo..', 'ooosSssdoSssdoSssdoSdo..', 'osSossdoossdoossdoosdo..', 'osssoddo.oddo.oddo.oo...', '.osssooooooooooooo......', '..ossssssssdo...........', '...oooooooo.............']
px_text(icon, 21, -2, FIST, {'o':'#2a1408', 'r':'#e0304c', 'R':'#ff7488', 'd':'#c87434', 'w':'#ffffff', 's':'#f0a058', 'S':'#ffcc90'})
for x, y in ((3, 14), (53, 18), (8, 30)): px_text(icon, x, y, STAR, SP)
big = icon.resize((1024, 1024), 0); mask = Image.new('L', (2048, 2048)); ImageDraw.Draw(mask).rounded_rectangle((0, 0, 2047, 2047), 420, fill=255); big.putalpha(mask.resize((1024, 1024), Image.LANCZOS)); big.save(R+'/icon.png')

# ---------- save ----------
raw = open(A+'atlas.bmp', 'rb').read(); off = struct.unpack('<I', raw[10:14])[0]
def bmp(im, path): data = im.transpose(Image.FLIP_TOP_BOTTOM).tobytes('raw', 'BGRA'); open(path, 'wb').write(raw[:2]+struct.pack('<IHHI', off+len(data), 0, 0, off)+raw[14:18]+struct.pack('<ii', *im.size)+raw[26:34]+struct.pack('<I', len(data))+raw[38:off]+data)
bmp(big.resize((256, 256), Image.LANCZOS), A+'icon.bmp'); L = [('sky_far', far), ('sky_near', near), ('sky_hill', hill), ('sky_wood', wood), ('logo', logo), ('sky_sun', sun()), ('sky_cloud0', cloud(118, 46, 1)), ('sky_cloud1', cloud(84, 34, 5)), ('sky_cloud2', cloud(56, 24, 8)), ('sky_isle0', isle(84, 66, 2)), ('sky_isle1', isle(58, 50, 5))]
sheet = Image.new('RGBA', (W, 1024)); x = y = row = 0; T = []
for name, im in L:
    if x+im.width > W: x = 0; y += row; row = 0
    sheet.paste(im, (x, y)); T.append(f'{name} {x} {y} {im.width} {im.height}'); x += im.width+1; row = max(row, im.height+1)
bmp(sheet.crop((0, 0, W, y+row)), A+'sky.bmp'); open(A+'sky.txt', 'w').write('\n'.join(T)+'\n'); print(*T, sep='\n')
