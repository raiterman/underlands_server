#!/usr/bin/env python3
"""Cuts art/blocks_sheet.png (16 x 12 pictures) into 32 x 32 blocks, adds movement, and puts them in cpp/assets/atlas.*
Also writes cpp/src/sheet_data.hpp with the new blocks.   python3 tools/sheet_blocks.py [preview.png]
Run it after src/items_cpp.js, which would bring the older pictures back."""
import colorsys, math, os, sys
import numpy as np
from PIL import Image
os.chdir(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
T, N, TAU = 32, 8, math.tau
SRC = Image.open('art/blocks_sheet.png').convert('RGBA')
XS = [i*96+2 for i in range(17)]; YS = [0, 92, 184, 276, 367, 450, 539, 628, 699, 773, 848, 926, 1020]

def cell(r, c):
    a = np.array(SRC.crop((XS[c-1]+3, YS[r-1]+3, XS[c]-2, YS[r]-2)))
    # the thin grey lines between the pictures
    for edge in (a[:2], a[-2:]): edge[edge[..., 3] < 200] = 0
    m = a[..., 3] > 120; ys, xs = np.where(m.sum(1) > 1)[0], np.where(m.sum(0) > 1)[0]
    return Image.fromarray(a[ys[0]:ys[-1]+1, xs[0]:xs[-1]+1])
def shrink(im, w, h, soft=False, colors=30):
    a = np.array(im).astype(float); al = a[..., 3:]/255; p = Image.merge('RGBA', [Image.fromarray(np.uint8(q)) for q in np.moveaxis(np.concatenate([a[..., :3]*al, a[..., 3:]], 2), 2, 0)])
    b = np.array(p.resize((w, h), Image.LANCZOS)).astype(float); al = np.maximum(b[..., 3:], 1)/255; rgb = np.clip(b[..., :3]/al, 0, 255)
    g = rgb.mean(2, keepdims=True); rgb = np.clip(((g+(rgb-g)*1.08)-128)*1.08+130, 0, 255)      # shrinking washes the picture out a little
    q = Image.fromarray(np.uint8(rgb)).quantize(colors, Image.MEDIANCUT, kmeans=2, dither=0).convert('RGB')
    alpha = b[..., 3] if soft else np.where(b[..., 3] > 115, 255, 0); return np.dstack([np.array(q), np.uint8(alpha)])
def full(r, c): im = cell(r, c); return shrink(im.crop((2, 2, im.width-2, im.height-2)), T, T)      # the outermost line has colours of its neighbours in it
def fit(im, hang=False, mid=False, tall=False, soft=False):
    k = min(T/im.width, T/im.height, .42); w, h = max(1, round(im.width*k)), max(1, round(im.height*k))
    if tall: w, h = T, T
    o = np.zeros((T, T, 4), np.uint8); x = (T-w)//2; y = 0 if hang else (T-h)//2 if mid else T-h; o[y:y+h, x:x+w] = shrink(im, w, h, soft); return o

# ---------- movement: each gives N pictures that loop ----------
def hsv(a): return np.array(Image.fromarray(a[..., :3]).convert('HSV')).astype(int)
def warm(a): h = hsv(a); return (a[..., 3] > 0)&((h[..., 0] < 45)|(h[..., 0] > 250))&(h[..., 1] > 60)&(h[..., 2] > 215)
def hue(a, lo, hi, s=90, v=70): h = hsv(a); return (a[..., 3] > 0)&(h[..., 0] >= lo)&(h[..., 0] <= hi)&(h[..., 1] > s)&(h[..., 2] > v)
blue = lambda a: hue(a, 120, 180); violet = lambda a: hue(a, 180, 235); anyc = lambda a: hue(a, 0, 255, 110, 90)
def light(a, m, k): b = a.astype(float); b[..., :3] = np.where(m[..., None], np.clip(b[..., :3]*k+(18*(k-1) if np.isscalar(k) else 0), 0, 255), b[..., :3]); return np.uint8(b)
def loop(f): return lambda a, im: [f(a, i, TAU*i/N) for i in range(N)]
def glow(mask, k=.17): return loop(lambda a, i, t: light(a, mask(a), 1+k*(.6*math.sin(t)+.35)))
def sway(amp=1.5, hang=False):
    def f(a, i, t):
        o = np.zeros_like(a)
        for y in range(T): o[y] = move(a[y], round(amp*math.sin(t)*((y if hang else T-1-y)/T)**1.3))
        return o
    return loop(f)
def move(row, d): o = np.zeros_like(row); o[max(0, d):T+min(0, d)] = row[max(0, -d):T-max(0, d)]; return o
def fire(a, im):
    m = warm(a); ys = np.where(m.any(1))[0]; lo, hi = ys.min(), ys.max(); out = []; under = a.copy(); h = hsv(a)
    for i in range(N):
        t = TAU*i/N; o = a.copy()
        for y in range(lo, hi+1):
            d = round(1.1*math.sin(t*1+(hi-y)*.75)*min(1, (hi-y)/4)); src = np.where(m[y])[0]
            if not d or not len(src): continue
            row = a[y].copy(); back = under[max(0, y-1)] if False else None
            for x in src:
                if 0 <= x+d < T and (m[y, x+d] or a[y, x+d, 3] == 0): row[x+d] = a[y, x]
            tail = src.min() if d > 0 else src.max()
            if a[y, max(0, tail-1), 3] == 0 or a[y, min(T-1, tail+1), 3] == 0: row[tail] = 0
            o[y] = row
        out.append(light(o, warm(o), 1+.1*math.sin(t*2+1)))
    return out
def shine(a, im):
    s = np.add.outer(np.arange(T), np.arange(T)); return [light(a, (a[..., 3] > 0)&(np.abs(s-(i*11-8)) < 4), 1.38) if i else a for i in range(N)]
def spin(step=45, mid=True):
    def f(a, im): return [fit(crop(im.rotate(-step*i, Image.BICUBIC, expand=False)), mid=True) for i in range(N)]
    return f
def crop(im): return im
def disco(a, im):
    out = []
    for i in range(N):
        h = hsv(a); u = np.add.outer(np.arange(T)//4*47, np.arange(T)//4*29); h[..., 0] = (h[..., 0]+u+i*32)%256; h[..., 1] = np.clip(h[..., 1]+70, 0, 255); h[..., 2] = np.clip(h[..., 2]+12*np.sin(u+TAU*i/N), 0, 255)
        b = np.array(Image.fromarray(np.uint8(h), 'HSV').convert('RGB')); m = np.zeros((T, T), bool); m[5:] = True; m &= a[..., 3] > 0; o = a.copy(); o[..., :3][m] = b[m]; out.append(o)
    return out
def swirl(mask, inner=1.):
    def f(a, im):
        m = mask(a); ys, xs = np.where(m); cy, cx = ys.mean(), xs.mean(); out = []
        for i in range(N):
            o = a.copy(); t = TAU*i/N
            for y, x in zip(ys, xs):
                dx, dy = x-cx, (y-cy)*.8; r = math.hypot(dx, dy); g = math.atan2(dy, dx); k = 1+.34*math.sin(g*2+r*.9-t)*min(1, r/2); o[y, x, :3] = np.clip(a[y, x, :3]*k+(26 if k > 1.2 else 0), 0, 255)
            out.append(o)
        return out
    return f
def flow(mask, up=False, k=.24, step=8):
    return loop(lambda a, i, t: light(a, mask(a), (1+k*np.sin(TAU*(np.arange(T)/step+(i if up else -i)/N)))[:, None, None]+.04))
def ripple(mask, amp=1.2):
    def f(a, i, t):
        m = mask(a); o = a.copy()
        for y in range(T):
            d = round(amp*math.sin(t+y*.7))
            for x in np.where(m[y])[0]:
                if 0 <= x-d < T and m[y, x-d]: o[y, x] = a[y, x-d]
        return light(o, m, (1+.1*np.sin(t+np.arange(T)*.8))[:, None, None])
    return loop(f)
def roll(mask):
    def f(a, i, t):
        m = mask(a); o = a.copy()
        for y in range(T):
            xs = np.where(m[y])[0]
            if len(xs) > 2: o[y, xs, :3] = np.roll(a[y, xs, :3], round(i*len(xs)/N), 0)
        return o
    return loop(f)
def belt(a, im):
    m = np.zeros((T, T), bool); ys, xs = np.where(hue(a, 20, 48, 120, 130)); y0, y1, x0, x1 = ys.min(), ys.max()+1, xs.min()-1, xs.max()+2; return [np.concatenate([a[:, :x0], np.concatenate([a[:y0, x0:x1], np.roll(a[y0:y1, x0:x1], round(i*(x1-x0)/3/N), 1), a[y1:, x0:x1]]), a[:, x1:]], 1) for i in range(N)]
def shock(a, im):
    m = hue(a, 125, 180, 70, 120); m[:, :7] = m[:, 25:] = False; out = []
    for i in range(N):
        o = a.copy(); o[m] = 0
        for y, x in zip(*np.where(m)):
            Y = y+round(1.6*math.sin(x*.9+TAU*i/N*(1 if y < 16 else -1))) 
            if 0 <= Y < T: o[Y, x] = a[y, x]
        out.append(light(o, hue(o, 120, 185, 40, 100), 1.25 if i%3 == 0 else 1))
    return out
def swing(a, im):
    p = Image.new('RGBA', (96, 150)); p.paste(im, (48-im.width//2-8, 75)); out = []
    for i in range(N): q = p.rotate(13*math.sin(TAU*i/N), Image.BICUBIC, center=(52, 75)).crop((0, 75, 96, 150)); o = np.zeros((T, T, 4), np.uint8); o[:25] = shrink(q, T, 25); out.append(o)
    return out
def screen(a, im):
    m = blue(a); return [light(a, m&(((np.arange(T)[:, None]-i*4)%T) < 5), 1.3) for i in range(N)]
def spark(a, im):
    m = warm(a); m[16:] = False; m[:, :16] = False; r = np.random.RandomState(5); out = []
    for i in range(N): o = light(a, m, 1+.25*(i%2)); q = m&(r.rand(T, T) < .3); o[q] = 0; out.append(o)
    return out
def beam(a, im): return flow(lambda a: a[..., 3] > 0, True, .2)(a, im)

# ---------- what every picture becomes ----------
# old blocks that get a new look: picture name -> (row, column, how, movement)
F, O, H, C, P = 'full', 'obj', 'hang', 'mid', 'plat'
leafy = sway(1.6); LOOK = {
 'grass':(1,1,F), 'dirt':(1,2,F), 'stone':(1,3,F), 'bedrock':(1,4,F), 'sand':(1,5,F), 'snow':(1,7,F), 'ice':(1,8,F,shine), 'lava':(1,10,F), 'cave':(1,13,F),
 'wood':(2,1,F), 'log':(2,2,F), 'brick':(2,8,F), 'glass':(3,8,F,shine), 'marble':(3,15,F), 'leaves':(5,10,F), 'emerald_blk':(3,2,F,shine), 'sapphire_blk':(3,3,F,shine), 'neon_blk':(4,6,F,glow(violet, .3)), 'royal_blk':(4,5,F,shine),
 'velvet':(5,1,F), 'vault':(6,10,F), 'lantern':(10,2,O,glow(warm)), 'chandelier':(10,4,H,fire), 'platform':(8,1,P), 'bank_platform':(8,5,P), 'door':(6,1,O), 'entrance':(6,6,O,flow(blue)), 'atm':(7,1,F,screen), 'roulette':(7,7,C),
 'musicbox':(7,5,O,shine), 'lock':(7,10,O,shine), 'platlock':(7,11,O,shine), 'furnace':(6,12,F), 'furnace_on':(6,11,F,fire),
 'b311':(3,14,F), 'b316':(2,9,F), 'b317':(2,11,F), 'b318':(2,12,F), 'b319':(2,7,F), 'b320':(2,10,F), 'b321':(3,9,F,shine), 'b322':(3,10,F,shine), 'b323':(3,11,F,shine), 'b324':(3,12,F,shine), 'b325':(3,13,F,shine),
 'b331':(2,14,F), 'b341':(3,6,F,shine), 'b342':(3,1,F,shine), 'b343':(3,4,F,shine), 'b344':(3,5,F,shine), 'b347':(2,3,F), 'b350':(2,4,F), 'b356':(4,12,F), 'b357':(4,13,F), 'b358':(4,14,F), 'b359':(4,15,F), 'b360':(11,16,O,glow(warm, .25)),
 'b366':(10,7,H,sway(1.4, True)), 'b369':(10,8,H,sway(1.4, True)), 'b371':(12,1,F), 'b372':(12,3,O), 'b373':(12,4,O,shine), 'b375':(12,6,O), 'b376':(5,2,F), 'b378':(5,3,F), 'b380':(5,4,F), 'b381':(1,1,F), 'b394':(2,15,F), 'b398':(4,11,F,ripple(lambda a: hue(a, 40, 100))), 'b399':(4,10,F)}
# new blocks: set name, price, then (name, row, column, how, movement, flags, hits, info)
S, W, B = 'solid', 'wall', 'open'      # full block / goes behind / people walk through it
SETS = [
 ('Stone Carvings', 120, [('Carved Stone',4,1,F,0,S,5,''),('Stone Puzzle Block',4,2,F,0,S,5,''),('Flower Relief',4,3,F,0,S,5,''),('Lily Relief',4,4,F,0,S,5,''),('Cobblestone',3,16,F,0,S,5,''),('Ivy Stone',2,5,F,0,S,5,'')]),
 ('Deep Earth', 160, [('Sandstone',1,6,F,0,S,3,''),('Magma Rock',1,11,F,glow(warm, .25),'solid glow',5,'Still warm inside.'),('Frozen Rock',1,12,F,shine,S,5,''),('Cave Hollow',1,14,F,0,W,3,'A dark hollow that goes behind blocks.'),('Blue Crystal Cave',1,15,F,glow(blue, .25),'wall glow',4,'Glowing crystals to go behind blocks.'),('Purple Crystal Cave',1,16,F,glow(violet, .25),'wall glow',4,'Glowing crystals to go behind blocks.')]),
 ('Workshop Blocks', 180, [('Gray Brick',2,6,F,0,S,5,''),('Steel Plate',2,13,F,0,S,6,''),('Tread Plate',5,16,F,0,S,6,''),('Stone Pillar',7,15,F,0,S,6,''),('Tech Block',4,9,F,flow(lambda a: hue(a, 115, 150), False, .35),'solid glow',5,'It hums quietly.'),('Greek Wood Carving',5,8,F,0,S,4,'')]),
 ('Bright Blocks', 260, [('Rainbow Block',2,16,F,'hue',S,4,'Its colours never stand still.'),('Pink Diamond',3,7,F,shine,S,6,''),('Golden Window',4,7,F,glow(warm, .12),'solid glow',4,'Warm light from the other side.'),('Sun Window',4,8,F,glow(warm, .16),'solid glow',4,'Lights up the dark.')]),
 ('Garden Walls', 120, [('Flower Wallpaper',5,5,F,0,W,2,'A wall that goes behind blocks.'),('Bamboo Wall',5,6,F,0,W,2,'A wall that goes behind blocks.'),('Straw Mat',5,7,F,0,W,2,'A wall that goes behind blocks.'),('Vine Lattice',5,14,F,0,W,2,'A wall that goes behind blocks.'),('Paper Screen',5,15,F,0,W,2,'A wall that goes behind blocks.')]),
 ('Treetops', 140, [('Blossom Leaves',5,9,F,0,S,2,''),('Autumn Leaves',5,11,F,0,S,2,''),('Cherry Leaves',5,12,F,0,S,2,''),('Frost Leaves',5,13,F,0,S,2,''),('Flower Meadow',12,16,F,0,S,3,'')]),
 ('Doors and Portals', 300, [('Iron Door',6,2,O,0,B,5,'People walk straight through it.'),('Golden Door',6,3,O,shine,B,5,'People walk straight through it.'),('Glass Door',6,4,O,shine,B,3,'People walk straight through it.'),('Magic Portal',6,5,O,swirl(violet),'open glow',5,'A swirling portal, for show.'),('Shadow Portal',6,7,O,flow(violet, True),'open glow',5,'Nobody knows where it leads.'),('Prison Bars',6,8,O,0,S,6,'Nobody gets through.'),('Bunker Door',6,9,F,0,S,8,'')]),
 ('Village', 220, [('Anvil',6,13,O,0,B,6,''),('Workbench',6,14,O,0,B,4,''),('Curio Shelf',6,15,F,0,B,4,''),('Bookshelf',6,16,F,0,B,4,''),('Library Shelf',12,11,F,0,B,4,''),('Bed',12,8,O,0,B,3,''),('Wooden Chair',12,9,O,0,B,2,''),('Wooden Table',12,10,O,0,B,2,''),('Log Stool',9,16,O,0,B,2,'')]),
 ('Arcade', 380, [('Computer',7,2,F,screen,'open glow',4,''),('Vending Machine',7,3,O,glow(anyc, .1),'open glow',5,''),('Gumball Machine',7,4,O,0,B,4,''),('Jukebox',7,6,O,glow(warm, .16),'open glow',5,''),('Globe',7,8,O,roll(lambda a: hue(a, 60, 180, 100, 60)),B,4,'It turns by itself.'),('Trophy',7,9,O,shine,B,4,'For the winner.'),('Disco Ball',10,10,H,disco,'open glow',4,'Party time!')]),
 ('Fancy Locks', 150, [('Purple Padlock',7,12,O,glow(violet),B,4,'Decoration only, it does not lock a world.'),('Heart Padlock',7,13,O,shine,B,4,'Decoration only, it does not lock a world.'),('Star Padlock',7,14,O,shine,B,4,'Decoration only, it does not lock a world.')]),
 ('Platforms', 180, [('Leaf Platform',8,2,P,0,'plat',2,'Jump up through it and stand on top.'),('Icicle Platform',8,3,P,0,'plat',2,'Jump up through it and stand on top.'),('Snow Platform',8,4,P,0,'plat',2,'Jump up through it and stand on top.'),('Hazard Platform',8,6,P,0,'plat',3,'Jump up through it and stand on top.')]),
 ('Movers', 450, [('Conveyor Belt',8,7,P,belt,'plat push',4,'Carries whoever stands on it to the right.'),('Spring Pad',8,8,'tall',0,'plat bounce',4,'Throws you high into the air.'),('Trampoline',8,10,'tall',0,'plat bounce',4,'Throws you high into the air.'),('Blue Lift Beam',8,11,'soft',beam,'open lift glow',4,'Lifts whoever steps into the light.'),('Golden Lift Beam',8,12,'soft',beam,'open lift glow',4,'Lifts whoever steps into the light.')]),
 ('Pipes and Gadgets', 200, [('Red Button',8,9,O,glow(lambda a: hue(a, 240, 255)|hue(a, 0, 12), .15),B,3,''),('Plasma Tube',8,13,O,flow(blue, True),'open glow',4,''),('Pipe Bend',8,14,C,0,B,4,''),('Pipe Joint',8,15,C,0,B,4,''),('Pipe Valve',8,16,C,0,B,4,''),('Security Camera',9,10,C,0,B,3,'Always watching.'),('Cannon',9,11,O,0,B,5,'')]),
 ('Traps', 500, [('Death Spikes',9,1,O,shine,'open hurt',5,'One touch and it is over.'),('Ice Spikes',9,2,H,shine,'open hurt',4,'Hangs from the ceiling and hurts.'),('Ruby Spikes',9,3,O,shine,'open hurt',5,'Pretty, but it hurts.'),('Spiked Mine',9,4,C,0,'open hurt',5,'Do not touch.'),('Swinging Mace',9,5,H,swing,'open hurt',5,'Do not touch.'),('Saw Blade',9,6,C,spin(),'open hurt',5,'It never stops spinning.'),('Laser',9,7,C,glow(warm, .22),'open hurt glow',5,'Do not touch the beam.'),('Fire Trap',9,8,O,fire,'open hurt glow',4,'Burns whoever steps in.'),('Electric Fence',9,9,O,shock,'open hurt glow',5,'Zap!')]),
 ('Explosives', 600, [('Bomb',9,12,O,0,'open bomb',2,'Break it and the blocks around it blow up. Locks and doors survive.'),('Fire Bomb',9,13,O,spark,'open bomb glow',2,'Break it for a bigger blast. Locks and doors survive.'),('Powder Crate',9,14,O,0,'solid bomb',3,'Break it for a bigger blast. Locks and doors survive.')]),
 ('Lights', 260, [('Torch',10,1,O,fire,'open glow',2,''),('Ceiling Lamp',10,3,H,glow(warm),'open glow',2,''),('Neon Tube',10,5,O,glow(violet, .25),'open glow',2,''),('Globe Lamp',10,6,O,glow(warm, .1),'open glow',2,''),('Garden Lantern',10,9,O,glow(warm),'open glow',2,'')]),
 ('Signs and Pictures', 160, [('Hanging Sign',10,11,O,0,B,2,''),('Wooden Board',10,12,C,0,B,2,''),('Empty Frame',10,13,C,0,B,2,''),('Sea Painting',10,14,C,ripple(blue),B,2,'The waves really move.'),('Night Painting',10,15,C,0,B,2,''),('Sunset Painting',10,16,C,glow(warm, .1),B,2,'')]),
 ('Plants', 200, [('Potted Plant',11,1,O,sway(1.3),B,2,''),('Hanging Ivy',11,2,H,sway(1.6, True),B,2,''),('Flower Box',11,3,O,sway(1),B,2,''),('Red Roses',11,4,O,sway(1),B,2,''),('Sunflower',11,5,O,leafy,B,2,''),('Red Mushroom',11,6,O,0,B,2,''),('Glowing Mushroom',11,7,O,glow(blue, .22),'open glow',2,'')]),
 ('Trees and Harvest', 220, [('Bonsai',11,8,O,sway(1.2),B,3,''),('Old Oak',11,9,O,sway(1.2),B,4,''),('Pine Tree',11,10,O,leafy,B,4,''),('Cactus',11,11,O,0,'open hurt',3,'Look, but do not touch.'),('Leafy Bamboo',11,12,O,leafy,B,2,''),('Bamboo Grove',11,13,O,leafy,B,2,''),('Hay Bale',11,14,F,0,S,2,''),('Harvest Pumpkin',11,15,O,0,B,2,'')]),
 ('Treasures', 420, [('Steel Crate',12,2,F,0,S,5,''),('Sapphire Chest',12,5,O,shine,B,5,''),('Frost Crate',12,7,F,shine,S,4,''),('Fountain',12,12,O,flow(blue),B,5,'Listen to the water.'),('Garden Pond',12,13,O,ripple(blue),B,4,''),('Cat Statue',12,14,O,0,B,5,'It guards your world.'),('Gravestone',12,15,O,0,B,5,'')])]
def make(r, c, how):
    im = cell(r, c)
    return full(r, c) if how == F else plat(im) if how == P else fit(im, tall=True) if how == 'tall' else soft(r, c) if how == 'soft' else fit(im, hang=how == H, mid=how == C)
def plat(im): h = min(T, round(im.height*T/im.width)); o = np.zeros((T, T, 4), np.uint8); o[:h] = shrink(im, T, h); return o
def soft(r, c): return shrink(SRC.crop((XS[c-1]+4, YS[r-1]+2, XS[c]-4, YS[r]-2)), T, T, True)
def rainbow(a, im):
    out = []
    for i in range(N): h = hsv(a); h[..., 0] = (h[..., 0]+i*256//N)%256; out.append(np.dstack([np.array(Image.fromarray(np.uint8(h), 'HSV').convert('RGB')), a[..., 3]]))
    return out
NEW, MOVES = {}, []
def add(name, r, c, how, mv=0):
    a = NEW['t_'+name] = make(r, c, how)
    if mv:
        fr = (rainbow if mv == 'hue' else mv)(a, cell(r, c)); MOVES.append((name, 1 if mv is shine else 0))
        for i, q in enumerate(fr): NEW[f'a_{name}_{i}'] = q
    return a
for n, q in LOOK.items(): add(n, *q)
# the remaining paper lanterns in their own colours
for n, d in (('b367', 34), ('b368', 82), ('b370', 232)):
    for k in [k for k in NEW if k.startswith(('t_b366', 'a_b366_'))]:
        a = NEW[k]; h = hsv(a); m = ((h[..., 0] < 20)|(h[..., 0] > 240))&(h[..., 1] > 110); h[..., 0] = np.where(m, d, h[..., 0]); h[..., 1] = np.where(m&(d > 200), h[..., 1]*.6, h[..., 1]); h[..., 2] = np.where(m, np.minimum(255, h[..., 2]*1.08), h[..., 2]); NEW[k.replace('b366', n)] = np.dstack([np.array(Image.fromarray(np.uint8(h), 'HSV').convert('RGB')), a[..., 3]])
    MOVES.append((n, 0))
wheel = cell(7, 7)
for i in range(8): NEW[f'wheel_{i}'] = fit(wheel.crop((0, 0, wheel.width, wheel.width)).rotate(-45*i, Image.BICUBIC), mid=True) if wheel.height >= wheel.width else NEW['t_roulette']
NEW['boom'] = fit(cell(9, 15), mid=True)

# ---------- ground that joins with its neighbours ----------
def inside(r, c, top=0):
    im = cell(r, c); w, h = im.size; k = round(w*.1); return np.array(im.crop((k, max(k, round(h*top)), w-k, h-k)).convert('RGB').resize((T+6, T+6), Image.LANCZOS)).astype(float)
def seamless(a):       # the six spare rows and columns fade into the opposite side
    for ax in (0, 1):
        b = np.moveaxis(a, ax, 0); o = b[:T].copy()
        for i in range(6): q = (i+1)/7; o[i] = b[i]*q+b[T+i]*(1-q)
        a = np.moveaxis(o, 0, ax)
    return a
def crisp(a): a = np.clip((a-128)*1.08+130, 0, 255); return np.array(Image.fromarray(np.uint8(a)).quantize(24, Image.MEDIANCUT, kmeans=2, dither=0).convert('RGB')).astype(float)
near = np.minimum.outer(np.minimum(np.arange(T), T-1-np.arange(T)), np.full(T, 99)); near = np.minimum(near, near.T)
def variants(a):
    out = [a]
    for q in (a[:, ::-1], np.roll(a, (T//2, T//2), (0, 1))): k = np.clip(near/5, 0, 1)[..., None]; out.append(q*k+a*(1-k))
    return out
def edges(name, r, c, masks, cap=None, frames=0, top=0):
    base = seamless(inside(r, c, top)); whole = full(r, c); Y, X = np.mgrid[0:T, 0:T]; M = T-1
    if frames: fr = [crisp(np.stack([[base[int(y+2.2*math.sin(TAU*(x/T+i/frames)))%T, int(x+2.2*math.sin(TAU*(y/T+i/frames)))%T] for x in range(T)] for y in range(T)])) for i in range(frames)]
    else: fr = [crisp(v) for v in variants(base)]
    for m in masks:
        u, rt, d, l = m&1, m&2, m&4, m&8; far = np.full((T, T), 99)
        for on, dist in ((u, Y), (rt, M-X), (d, M-Y), (l, X)):
            if on: far = np.minimum(far, dist)
        gone = np.zeros((T, T), bool)
        for on, dist in ((u and l, X+Y), (u and rt, M-X+Y), (d and rt, M-X+M-Y), (d and l, X+M-Y)):
            if on: gone |= dist < 3; far = np.where(dist < 6, 0, far)
        for bit, dist in ((16, X+Y), (32, M-X+Y), (64, M-X+M-Y), (128, X+M-Y)):
            if m&bit: far = np.where(dist < 3, 1, far)
        dark = np.percentile(base.reshape(-1, 3), 12, 0)*.62
        for v, tex in enumerate(fr):
            o = tex.copy(); o[far == 0] = dark; q = far == 1; lit = (Y < T//2) if u else np.zeros((T, T), bool); o[q] = np.where(lit[q][:, None], np.minimum(255, tex[q]*1.22+8), tex[q]*.8)
            if cap is not None and u:
                g = cap[:, :, 3] > 0; hsvc = hsv(cap); green = capmask(cap); xs = X.copy()
                if not l: xs = np.where(X < 4, X+T//2-2, xs)
                if not rt: xs = np.where(X > M-4, X-T//2+3, xs)
                gm = green[Y, xs]; o[gm] = cap[Y, xs][gm][:, :3]
            NEW[f'e_{name}_{m}_{v}'] = np.dstack([np.uint8(np.clip(o, 0, 255)), np.where(gone, 0, 255).astype(np.uint8)])
def capmask(a): h = hsv(a); m = (h[..., 0] > 38)&(h[..., 0] < 115)&(h[..., 1] > 70); m[15:] = False; m |= np.arange(T)[:, None] < 4; return m
raw = Image.open('cpp/assets/atlas.bmp') if False else None
import struct
buf = open('cpp/assets/atlas.bmp', 'rb').read(); off, aw, ah = struct.unpack_from('<I', buf, 10)[0], *struct.unpack_from('<ii', buf, 18)
px = np.frombuffer(buf, np.uint8, aw*ah*4, off).reshape(ah, aw, 4)[::-1][..., [2, 1, 0, 3]]; OLD = {}
for l in open('cpp/assets/atlas.txt').read().split('\n'):
    if l: n, *b = l.split(); x, y, w, h = map(int, b); OLD[n] = px[y:y+h, x:x+w].copy()
masks = sorted({int(n.split('_')[2]) for n in OLD if n.startswith('e_dirt_')})
grass = full(1, 1)
for a in (('dirt', 1, 2, grass), ('bedrock', 1, 4), ('sand', 1, 5), ('snow', 1, 7), ('cave', 1, 13), ('leaves', 5, 10), ('ice', 1, 8)): edges(a[0], a[1], a[2], masks, a[3] if len(a) > 3 else None, 0, .3 if a[0] == 'ice' else 0)
edges('lava', 1, 10, masks, None, 4)

# ---------- the new blocks for the game ----------
BASE = 1000; rows, sets, k = [], [], BASE; flags = {f:[] for f in ('open', 'plat', 'hurt', 'glow', 'bounce', 'push', 'lift', 'bomb', 'thin')}
for f, (title, price, items) in enumerate(SETS):
    ids = []
    for name, r, c, how, mv, fl, hp, info in items:
        k += 1; ids.append(k); a = add(f'n{k}', r, c, how, mv); m = a[..., 3] > 200; q = a[m][:, :3].astype(float); L = q.mean(1); cols = [q.mean(0), q[L <= np.percentile(L, 25)].mean(0), q[L >= np.percentile(L, 80)].mean(0)]
        rows.append('  {%d,"%s","n%d",%d,0,0,{%s},"%s",%s},' % (k, name, k, hp, ','.join('0x%02x%02x%02x' % tuple(int(v) for v in c) for c in cols), info or 'A block, ready to place.', 'true' if 'wall' in fl else 'false'))
        if 'solid' in fl and how != F: fl += ' thin'
        for q in fl.split():
            if q in flags: flags[q].append(k)
    sets.append('  {"%s",%d,{%s}},' % (title, price, ','.join(map(str, ids))))
open('cpp/src/sheet_data.hpp', 'w').write('// Generated by tools/sheet_blocks.py from art/blocks_sheet.png. Do not edit by hand.\nconstexpr int SHEET = %d, SHEET_END = %d;\ninline const Item SHEET_BLOCKS[] = {\n%s\n};\nstruct BlockSet { const char* name; int price; std::vector<int> items; };\ninline const std::vector<BlockSet> SHEET_SETS = {\n%s\n};\n' % (BASE, k, '\n'.join(rows), '\n'.join(sets))
  + ''.join('inline bool sheet%s(int k) { static const auto t = [] { std::bitset<SHEET_END+1> b; for (int i : {%s}) b[i] = true; return b; }(); return k > SHEET && k <= SHEET_END && t[k]; }\n' % (n.capitalize(), ','.join(map(str, v))) for n, v in flags.items())
  + '// pictures that move: 0 all the time, 1 a gleam now and then\nstruct Moving { const char* img; int kind; };\ninline const Moving MOVING[] = {%s};\n' % ','.join('{"%s",%d}' % q for q in MOVES))

# ---------- things on the ground, then pack everything again ----------
sys.path.insert(0, 'tools'); from ui_skins import skins; from trees import trees, inked
def small(s): z = min(1, 16/max(s.shape[:2])); return inked(shrink(Image.fromarray(s), max(1, round(s.shape[1]*z)), max(1, round(s.shape[0]*z)), False, 16) if z < 1 else s)
from rings import rings
NEW.update(rings()); NEW.update({'drop_'+n: inked(a) for n, a in rings().items() if n[0] == 'g'}); NEW.update(trees({**OLD, **NEW})); ALL = {**OLD, **NEW}
for n in [n for n in ALL if n.startswith(('t_', 'seed_', 'gear_', 'gem_'))]:
    if 'drop_'+n in ALL or n.startswith('t_n'): NEW['drop_'+n] = small(ALL[n])
for n in [n for n in OLD if n.startswith(('a_', 'e_lava_', 't_n1'))]: del OLD[n]
NEW.update(skins({**OLD, **NEW}['t_bedrock'] if 't_bedrock' in {**OLD, **NEW} else {**OLD, **NEW}['e_bedrock_0_0'], {**OLD, **NEW}['e_dirt_0_0']))
ALL = {**OLD, **NEW}; L = sorted(ALL, key=lambda n: (-ALL[n].shape[0], -ALL[n].shape[1], n)); AW = 2048; x = y = row = 0; at = {}
for n in L:
    h, w = ALL[n].shape[:2]
    if x+w > AW: x, y, row = 0, y+row+1, 0
    at[n] = (x, y, w, h); x += w+1; row = max(row, h)
AH = y+row; out = np.zeros((AH, AW, 4), np.uint8)
for n, (x, y, w, h) in at.items(): out[y:y+h, x:x+w] = ALL[n]
head = bytearray(buf[:off]); data = out[::-1][..., [2, 1, 0, 3]].tobytes(); struct.pack_into('<I', head, 2, off+len(data)); struct.pack_into('<ii', head, 18, AW, AH); struct.pack_into('<I', head, 34, len(data))
open('cpp/assets/atlas.bmp', 'wb').write(bytes(head)+data); open('cpp/assets/atlas.txt', 'w').write(''.join('%s %d %d %d %d\n' % (n, *at[n]) for n in L))
print(len(NEW), 'resim,', k-BASE, 'yeni blok,', len(MOVES), 'hareketli, atlas', AW, 'x', AH)
if len(sys.argv) > 1:
    names = [n for n in NEW if n.startswith('t_')]; o = Image.new('RGBA', (24*34, (len(names)+23)//24*34+7*32+8), (110, 180, 235, 255))
    for i, n in enumerate(names): s = Image.fromarray(NEW[n]); o.paste(s, (i%24*34, i//24*34), s)
    y0 = (len(names)+23)//24*34+4; g = lambda i, j: 0 <= i < 8 and 0 <= j < 5 and (i, j) not in ((3, 2), (0, 0), (7, 0), (6, 0))
    for q, n in enumerate(('dirt', 'sand', 'snow')):
        for j in range(5):
            for i in range(8):
                if g(i, j):
                    u, r, d, l = not g(i, j-1), not g(i+1, j), not g(i, j+1), not g(i-1, j); m = u|r<<1|d<<2|l<<3|(not u and not l and not g(i-1, j-1))<<4|(not u and not r and not g(i+1, j-1))<<5|(not d and not r and not g(i+1, j+1))<<6|(not d and not l and not g(i-1, j+1))<<7; s = Image.fromarray(NEW[f'e_{n}_{m}_{(i*7+j*13)%3}']); o.paste(s, (q*270+i*32, y0+j*32), s)
    o.resize((o.width*2, o.height*2), 0).save(sys.argv[1])
    mv = [n for n, _ in MOVES if _ == 0]; o = Image.new('RGBA', (3*8*33+12, (len(mv)+2)//3*34), (110, 180, 235, 255))
    for i, n in enumerate(mv):
        for f in range(8): s = Image.fromarray(NEW[f'a_{n}_{f}']); o.paste(s, (i%3*268+f*33, i//3*34), s)
    o.resize((o.width*2, o.height*2), 0).save(sys.argv[1].replace('.png', '_mv.png'))
