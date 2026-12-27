"""App icon from the game's own art:  python3 tools/make_icon.py   (needs Pillow and a C++ compiler)"""
import os, random, struct, subprocess, sys, tempfile
from PIL import Image, ImageChops, ImageDraw, ImageFilter
R = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'); A = R+'/cpp/assets/'
raw = open(A+'atlas.bmp', 'rb').read(); off = struct.unpack('<I', raw[10:14])[0]; w, h = struct.unpack('<ii', raw[18:26]); at = Image.frombytes('RGBA', (w, h), raw[off:], 'raw', 'BGRA', 0, -1)
box = {l.split()[0]: list(map(int, l.split()[1:])) for l in open(A+'atlas.txt')}
def spr(n): x, y, a, b = box[n]; return at.crop((x, y, x+a, y+b))
with tempfile.TemporaryDirectory() as d:
    subprocess.check_call(['c++', '-std=c++20', R+'/tools/icon.cpp', '-o', d+'/i']); man = Image.frombytes('RGBA', (80, 72), subprocess.check_output([d+'/i']+sys.argv[1:]))
N, K = 1024, 22; man = man.crop(man.getbbox()); block = spr('e_dirt_15_0').resize((17, 17), Image.BOX); block.putalpha(255)
art = Image.new('RGBA', (47, 47)); mx, my = 16, 42-man.height; art.alpha_composite(man, (mx, my)); art.alpha_composite(block, (4, 11)); [art.putpixel((x, y), c) for y, row in ((20, 'kwwwwk'), (21, '.krrk.')) for x, q in enumerate(row, 24) for c in [{'k': (40, 16, 8, 255), 'w': (255, 255, 255, 255), 'r': (208, 32, 40, 255)}.get(q)] if c]; art = art.resize((47*K, 47*K), 0); full = Image.new('RGBA', (N, N)); full.alpha_composite(art, (0, 0))
g = Image.new('RGB', (256, 256)); px = g.load()
for y in range(256):
    for x in range(256):
        q = min(1, (((x-128)/150)**2+((y-165)/165)**2)**.5); a, b, c = ((235, 255, 255), (20, 190, 245), (2, 52, 78)); t = q*2; m = (a, b) if t < 1 else (b, c); t %= 1.0000001 if t < 1 else 1; t = q*2-(0 if q < .5 else 1); px[x, y] = tuple(int(u+(v-u)*t) for u, v in zip(*m))
bg = g.resize((N, N), Image.BICUBIC).convert('RGBA'); random.seed(4); dots = Image.new('RGBA', (N, N), (170, 250, 255, 0)); D = ImageDraw.Draw(dots)
for _ in range(34): x, y, r = random.randrange(40, 984), random.randrange(380, 900), random.choice((4, 5, 6, 9, 14)); D.ellipse((x-r, y-r, x+r, y+r), fill=(170, 250, 255, 230))
bg.alpha_composite(dots.filter(ImageFilter.GaussianBlur(7))); bg.alpha_composite(dots.filter(ImageFilter.GaussianBlur(2)))
D = ImageDraw.Draw(bg); gy = 42*K; D.rectangle((0, gy, N, N), fill=(20, 140, 44)); D.rectangle((0, gy, N, gy+K), fill=(64, 224, 60)); D.rectangle((0, gy+K, N, gy+K+10), fill=(34, 176, 52))
for i in range(0, N, K*2): D.rectangle((i, gy+K+10, i+K, gy+K*2), fill=(26, 160, 48))
glow = Image.new('RGBA', (N, N), (90, 240, 255, 255)); glow.putalpha(full.getchannel('A').filter(ImageFilter.GaussianBlur(22)).point(lambda v: min(255, v*2))); bg.alpha_composite(glow); bg.alpha_composite(full)
mask = Image.new('L', (N*2, N*2)); ImageDraw.Draw(mask).rounded_rectangle((0, 0, N*2-1, N*2-1), 400, fill=255); bg.putalpha(mask.resize((N, N), Image.LANCZOS))
bg.save(R+'/icon.png'); s = bg.resize((256, 256), Image.LANCZOS); data = s.transpose(Image.FLIP_TOP_BOTTOM).tobytes('raw', 'BGRA')
open(A+'icon.bmp', 'wb').write(raw[:2]+struct.pack('<IHHI', off+len(data), 0, 0, off)+raw[14:18]+struct.pack('<ii', 256, 256)+raw[26:34]+struct.pack('<I', len(data))+raw[38:off]+data)
