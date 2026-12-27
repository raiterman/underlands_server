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
def mountains(w, h, top, light, mid, dark, haze, snow=None, line=0):
    im = np.zeros((h, w, 4), np.uint8); slope = np.roll(top, -3)-np.roll(top, 3); y0 = h-top; X = np.arange(w)
    face = np.zeros((h, w)); drift = np.zeros(w)
    for y in range(h):
        d = y-y0; on = d >= 0; # light falls from the upper left; ridges run down the faces
        u = np.sin((X+d*.55)*2*np.pi*round(w/37)/w)+.7*np.sin((X-d*.8)*2*np.pi*round(w/23)/w+1.3)+np.clip(slope, -4, 4)*np.exp(-np.clip(d, 0, 99)/26)*.75
        c = np.where((u > .55)[:, None], rgb(light), np.where((u < -.6)[:, None], rgb(dark), rgb(mid))).astype(float)
        if snow: lim = line+5*np.sin(X*2*np.pi*round(w/11)/w)+3*np.sin(X*2*np.pi*round(w/5)/w+2); s = (h-y) > lim; c = np.where(s[:, None], np.where((u > -.2)[:, None], rgb(snow[0]), rgb(snow[1])), c)
        t = np.clip((y/h-.35)*1.3, 0, .8); t = round(t*8)/8; c = c*(1-t)+np.array(rgb(haze))*t; c[:, 3] = 255; im[y][on] = c[on]
    return Image.fromarray(im)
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
    g = np.random.default_rng(seed); Y, X = np.mgrid[0:h, 0:w]; on = np.zeros((h, w), bool); hi = np.zeros((h, w), bool); n = 7
    for i in range(n): u = (i+.5)/n; r = h*(.22+.3*np.sin(np.pi*u)*g.uniform(.75, 1.1)); cx = w*(.1+.8*u); cy = h*.78-r*.75; on |= np.hypot(X-cx, Y-cy) < r; hi |= np.hypot(X-cx+r*.12, Y-cy+r*.2) < r*.86
    on |= (np.abs(X-w/2) < w*.42) & (np.abs(Y-h*.72) < h*.1); on &= Y < h*.82; px = np.zeros((h, w, 4), np.uint8); px[on] = rgb('#cfe6f8'); px[on & hi & (Y < h*.62)] = rgb('#ffffff'); px[on & (Y > h*.72)] = rgb('#a8cdec'); return Image.fromarray(px)
def sun(n=112):
    Y, X = np.mgrid[0:n, 0:n]-(n-1)/2; d = np.hypot(X, Y); a = np.arctan2(Y, X); px = np.zeros((n, n, 4), np.uint8)
    for r, al in ((55, 26), (47, 34), (39, 48)): px[d < r] = (255, 244, 190, al)
    ray = (np.cos(a*12) > .35) & (d < np.where(np.cos(a*6) > 0, 38, 33)) & (d > 25); px[ray] = rgb('#ffe680'); px[d < 24] = rgb('#f8a81c'); px[d < 22.6] = rgb('#ffd23c'); px[(d < 22.6) & (np.hypot(X+4, Y+4) < 18.5)] = rgb('#ffe668'); px[np.hypot(X+8, Y+8) < 7] = rgb('#fff8c8'); return Image.fromarray(px)

W = 1024
far = mountains(W, 190, np.clip(ridge(W, 12, 70, 184, 15, 3), 30, 186), '#a9c6ea', '#8fb0dc', '#7898cc', '#cfe8f8', ('#ffffff', '#cfe0f6'), 122)
near = mountains(W, 140, np.clip(ridge(W, 16, 44, 132, 11, 12), 20, 136), '#7fc0a8', '#62a89c', '#4c8c8c', '#b4e0d4')
hill = hills(W, 120, 74+waves(W, [(2, 13, .4), (3, 9, 2.1), (7, 4, 1), (13, 1.5, 0)]), ['#c8f078', '#94d858', '#74c44c', '#62b048'], 5)
wood = leafy(W, 170, 100+waves(W, [(3, 9, 1), (5, 6, 2.6), (11, 3, 0)]), 26, ['#1f6c40', '#2c8848', '#48a850', '#7ccc58'], '#5c4028', 9, '#1c6440')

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
bmp(big.resize((256, 256), Image.LANCZOS), A+'icon.bmp'); L = [('sky_far', far), ('sky_near', near), ('sky_hill', hill), ('sky_wood', wood), ('logo', logo), ('sky_sun', sun()), ('sky_cloud0', cloud(118, 46, 1)), ('sky_cloud1', cloud(84, 34, 5)), ('sky_cloud2', cloud(56, 22, 8))]
sheet = Image.new('RGBA', (W, 1024)); x = y = row = 0; T = []
for name, im in L:
    if x+im.width > W: x = 0; y += row; row = 0
    sheet.paste(im, (x, y)); T.append(f'{name} {x} {y} {im.width} {im.height}'); x += im.width+1; row = max(row, im.height+1)
bmp(sheet.crop((0, 0, W, y+row)), A+'sky.bmp'); open(A+'sky.txt', 'w').write('\n'.join(T)+'\n'); print(*T, sep='\n')
