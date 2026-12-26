# python3 src/make_gifs.py  (needs Pillow) -> gif/*.gif from animations/*.png
import json, os
from PIL import Image
root = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..')
meta = json.load(open(f'{root}/spritesheet.json')); os.makedirs(f'{root}/gif', exist_ok=True)
for n, a in meta['animations'].items():
    s = Image.open(f'{root}/animations/{n}.png').convert('RGBA'); fr = []
    for i in range(a['frames']):
        c = s.crop((i*64, 0, i*64+64, 64)).resize((384, 384), 0)
        p = c.convert('RGB').quantize(63, dither=0); p.paste(255, mask=c.getchannel('A').point(lambda v: 255 if v < 128 else 0)); fr.append(p)
    d = [round(1000/a['fps'])]*len(fr)
    if not a['loop']: d[-1] = 800
    fr[0].save(f'{root}/gif/{n}.gif', save_all=True, append_images=fr[1:], duration=d, loop=0, transparency=255, disposal=2)
