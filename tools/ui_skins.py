"""Panels, buttons, slots and icons of the HUD, made from the block textures so that both look like one set. Used by tools/sheet_blocks.py."""
import numpy as np
INK = (24, 18, 38)          # the same dark line that goes around the character
def grain(tex):             # -1..1 light and dark of a block picture, 32 x 32
    a = tex[..., :3].astype(float).mean(2); a -= a.mean(); return np.clip(a/(2.2*a.std()+1e-6), -1, 1)
def rgb(c): return np.array([c >> 16 & 255, c >> 8 & 255, c & 255], float)
def corners(o, n=1):
    h, w = o.shape[:2]
    for k in range(n):
        for j in range(n-k): o[k, [j, w-1-j]] = 0; o[h-1-k, [j, w-1-j]] = 0
def steps(g, n=5): return np.round((g+1)/2*(n-1))/(n-1)*2-1          # few clean shades, like the blocks
def plate(size, light, mid, dark, body, g, k, button=False):
    n = size; o = np.zeros((n, n, 4), np.uint8); o[..., 3] = 255; o[..., :3] = INK; L, M, D, B = map(rgb, (light, mid, dark, body))
    i = np.arange(n); t = steps(np.tile(g, (2, 2))[(i-4)%32][:, (i-4)%32]); o[4:-4, 4:-4, :3] = np.clip(B*(1+k*t[4:-4, 4:-4, None]), 0, 255)
    def ring(d, top, side, bot): o[d:n-d, d:n-d, :3][[0]] = top; o[d+1:n-d-1, d, :3] = side; o[d+1:n-d-1, n-1-d, :3] = side; o[n-1-d, d:n-d, :3] = bot
    if button: ring(1, L, M, D); ring(2, M, M, D); ring(3, B*1.08, B, B*.86)
    else: ring(1, L, M, M*.8); ring(2, M, M*.82, D); ring(3, B*.55, B*.62, B*.8)
    corners(o, 2); o[1, 1] = o[1, n-2] = o[n-2, 1] = o[n-2, n-2] = (*INK, 255); return o
def slot(frame, inside, g):
    n = 20; o = np.zeros((n, n, 4), np.uint8); o[..., 3] = 255; o[..., :3] = INK; F, I = rgb(frame), rgb(inside); o[1:-1, 1:-1, :3] = F; o[1, 1:-1, :3] = np.minimum(255, F*1.25+12); o[-2, 1:-1, :3] = F*.68
    o[2:-2, 2:-2, :3] = I*(1+.09*steps(g[:16, :16])[..., None]); o[2, 2:-2, :3] = I*.62; o[3:-2, 2, :3] = I*.74; corners(o); return o
def icon(rows, pal, line=True):
    h, w = len(rows), len(rows[0]); on = np.zeros((h+2, w+2), bool); o = np.zeros((h+2, w+2, 4), np.uint8)
    for j, r in enumerate(rows):
        for i, c in enumerate(r):
            if c != '.': on[j+1, i+1] = True; o[j+1, i+1] = (*rgb(pal[c]).astype(int), 255)
    if line:
        p = np.pad(on, 1); r = p[:-2, 1:-1]|p[2:, 1:-1]|p[1:-1, :-2]|p[1:-1, 2:]; o[r&~on] = (*INK, 255)
    return o
W = {'w': 0xfffdf4, 's': 0xc4d2e4, 'd': 0x5a6a88}
def skins(stone, soft):
    a, b = grain(stone), grain(soft); q = {}
    q['skin_panel'] = plate(40, 0xb4e2f0, 0x6cb0cc, 0x34627e, 0x2c5c7c, a, .13); q['skin_steel'] = q['skin_panel'].copy()
    q['skin_field'] = plate(40, 0x5c90ac, 0x44748e, 0x2a4c64, 0x1c3a54, a, .10)
    for n, L, M, D, B in (('blue', 0xc4f0ff, 0x68b8dc, 0x2c6488, 0x4a98c0), ('card', 0xa8dcf0, 0x5c9cc0, 0x2c5876, 0x3c7498), ('green', 0xd0ff90, 0x74d43c, 0x2c7c24, 0x4cb42c), ('red', 0xffb0a0, 0xec5048, 0x8c1c30, 0xc83440),
                          ('grey', 0xb0bcc8, 0x8090a0, 0x485466, 0x647486), ('gold', 0xfff0a0, 0xf4bc38, 0x9c5c18, 0xc88824), ('crimson', 0xff9cac, 0xd44464, 0x701834, 0x8c2444)): q['skin_'+n] = plate(40, L, M, D, B, b, .085, True)
    for n, c in (('blue', 0x5cacd0), ('green', 0x64bc54), ('grey', 0x54748c), ('orange', 0xf49434), ('purple', 0xa874dc), ('tan', 0xdcb878)): q['cell_'+n] = slot(c, 0x1c3a54 if n != 'grey' else 0x28506c, a)
    q['ui_list'] = icon(['ww.wwwwwwww', 'ss.ssssssss', '...........', '...........', 'ww.wwwwwwww', 'ss.ssssssss', '...........', '...........', 'ww.wwwwwwww', 'ss.ssssssss'], W)
    q['ui_bubble'] = icon(['..wwwwwwww..', '.wwwwwwwwww.', 'wwwwwwwwwwww', 'wwddwddwddww', 'wwddwddwddww', 'wwwwwwwwwwww', '.wwwwwwwwww.', '..ssswwsss..', '....sww.....', '.....sw.....'], W)
    q['ui_zoomIn'] = icon(['...www...', '...www...', '...www...', 'wwwwwwwww', 'wwwwwwwww', 'sssswssss'.replace('w', 'w'), '...www...', '...www...', '...sss...'], W)
    q['ui_zoomOut'] = icon(['wwwwwwwww', 'wwwwwwwww', 'sssssssss'], W)
    h = plate(40, 0xc4f0ff, 0x68b8dc, 0x2c6488, 0x4a98c0, b, .085, True); o = np.zeros((9, 30, 4), np.uint8); o[:5] = np.concatenate([h[:5, :15], h[:5, -15:]], 1); o[5:] = np.concatenate([h[6:10, :15], h[6:10, -15:]], 1)
    for y in (3, 6): o[y, 8:22] = (*rgb(0xeefaff).astype(int), 255); o[y+1, 8:22] = (*rgb(0x2c6488).astype(int), 255)
    q['ui_handle'] = o; return q
