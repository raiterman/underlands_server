// node src/export.js  -> parts, sprite sheets, rig.json, spine.json
const fs = require('fs'), zlib = require('zlib'), path = require('path');
const R = require('./rig.js'), OUT = path.join(__dirname, '..');
const crcT = Array.from({length:256}, (_, n) => { for (let k=0;k<8;k++) n = n&1 ? 0xedb88320^(n>>>1) : n>>>1; return n>>>0; });
const crc = b => { let c = ~0; for (const x of b) c = crcT[(c^x)&255]^(c>>>8); return (~c)>>>0; };
function png(file, w, h, rgba) {
  const chunk = (t, d) => { const b = Buffer.concat([Buffer.from(t), d]), o = Buffer.alloc(d.length+12); o.writeUInt32BE(d.length); b.copy(o, 4); o.writeUInt32BE(crc(b), d.length+8); return o; };
  const ih = Buffer.alloc(13); ih.writeUInt32BE(w); ih.writeUInt32BE(h, 4); ih[8]=8; ih[9]=6;
  const raw = Buffer.alloc(h*(w*4+1)); for (let y=0;y<h;y++) Buffer.from(rgba.buffer, rgba.byteOffset+y*w*4, w*4).copy(raw, y*(w*4+1)+1);
  fs.mkdirSync(path.dirname(file), {recursive:true});
  fs.writeFileSync(file, Buffer.concat([Buffer.from([137,80,78,71,13,10,26,10]), chunk('IHDR',ih), chunk('IDAT',zlib.deflateSync(raw)), chunk('IEND',Buffer.alloc(0))]));
}
const r3 = v => Math.round(v*1000)/1000 + 0;
for (const [n, im] of Object.entries(R.IMG)) {
  const b = new Uint8Array(im.w*im.h*4); im.base.forEach((c, i) => { if (c) b.set([...R.RGB[c-1], 255], i*4); }); png(`${OUT}/parts/${n}.png`, im.w, im.h, b);
}
const S = 64, OX = 32, OY = 56, names = Object.keys(R.ANIMS), cols = Math.max(...names.map(n => R.ANIMS[n].frames.length));
const sheet = new Uint8Array(cols*S*names.length*S*4), meta = { image:'spritesheet.png', frameWidth:S, frameHeight:S, pivot:{x:OX,y:OY}, facing:'left', animations:{} };
names.forEach((n, row) => {
  const a = R.ANIMS[n], strip = new Uint8Array(a.frames.length*S*S*4), W = a.frames.length*S;
  a.frames.forEach((p, i) => { const f = new Uint8Array(S*S*4); R.render(p, f, S, S, OX, OY);
    for (let y=0;y<S;y++) { const l = f.subarray(y*S*4, (y+1)*S*4); strip.set(l, (y*W+i*S)*4); sheet.set(l, ((row*S+y)*cols*S+i*S)*4); } });
  png(`${OUT}/animations/${n}.png`, W, S, strip);
  meta.animations[n] = { row, frames:a.frames.length, fps:a.fps, loop:a.loop };
});
png(`${OUT}/spritesheet.png`, cols*S, names.length*S, sheet);
fs.writeFileSync(`${OUT}/spritesheet.json`, JSON.stringify(meta, null, 2));
const still = new Uint8Array(21*34*4); R.render({}, still, 21, 34, 10.5, 34); png(`${OUT}/character.png`, 21, 34, still);

// Spine 4.1 JSON (y up, counter-clockwise rotation)
const sp = { skeleton:{ spine:'4.1.24', x:-10.5, y:0, width:21, height:34, images:'./parts/' },
  bones: R.BONES.map(b => { const p = R.B[b.parent]; return p ? { name:b.name, parent:b.parent, x:r3(b.x-p.x), y:r3(p.y-b.y) } : { name:b.name }; }),
  slots: R.SLOTS.map(s => { const a = R.partFor(s, {}); return { name:s.name, bone:R.IMG[a].bone, attachment:a }; }),
  skins:[{ name:'default', attachments:{} }], animations:{} };
for (const s of R.SLOTS) { const o = sp.skins[0].attachments[s.name] = {};
  for (const a of s.variants ? Object.values(s.variants) : [s.name]) { const im = R.IMG[a], b = R.B[im.bone]; o[a] = { x:r3(im.x+im.w/2-b.x), y:r3(b.y-im.y-im.h/2), width:im.w, height:im.h }; } }
for (const [n, a] of Object.entries(R.ANIMS)) {
  const fr = a.loop ? [...a.frames, a.frames[0]] : a.frames, bones = {}, slots = {};
  for (const b of R.BONES) {
    const g = k => fr.map(p => (p[b.name]||{})[k]||0), r = g('r'), x = g('x'), y = g('y'), o = {};
    for (let i=1;i<r.length;i++) { while (r[i]-r[i-1]>180) r[i]-=360; while (r[i]-r[i-1]<-180) r[i]+=360; }
    if (r.some(v => Math.abs(v)>1e-3)) o.rotate = r.map((v,i) => ({ time:r3(i/a.fps), value:r3(-v) }));
    if ([...x,...y].some(v => Math.abs(v)>1e-3)) o.translate = x.map((v,i) => ({ time:r3(i/a.fps), x:r3(v), y:r3(-y[i]) }));
    if (Object.keys(o).length) bones[b.name] = o;
  }
  for (const s of R.SLOTS) if (s.variants) { let last; const keys = []; fr.forEach((p,i) => { const v = R.partFor(s,p); if (v!==last) keys.push({ time:r3(i/a.fps), name:v }); last = v; }); slots[s.name] = { attachment:keys }; }
  sp.animations[n] = { slots, bones };
}
fs.writeFileSync(`${OUT}/underlands.spine.json`, JSON.stringify(sp, null, 1));

// tiles, backdrop, UI
const A = require('./art.js'), tn = Object.keys(A.TILES), ts = new Uint8Array(tn.length*32*32*4);
tn.forEach((n, i) => { const t = A.TILES[n]; png(`${OUT}/tiles/${n}.png`, t.w, t.h, t.d); for (let y=0;y<32;y++) ts.set(t.d.subarray(y*128, y*128+128), (y*tn.length*32+i*32)*4); });
png(`${OUT}/tiles/tileset.png`, tn.length*32, 32, ts);
for (const [n, l] of Object.entries(A.LAYERS)) png(`${OUT}/tiles/forest_${n}.png`, l.w, l.h, l.d);
for (const [n, l] of Object.entries(A.FLAGS)) png(`${OUT}/ui/flag_${n}.png`, l.w, l.h, l.d);
fs.mkdirSync(`${OUT}/ui`, {recursive:true});
const { ITEMS } = require('./sim.js'), im = (f, l) => png(`${OUT}/items/${f}.png`, l.w, l.h, l.d);
A.STARS.forEach((g, n) => im(`star_${n}`, g));
for (const [n, g] of Object.entries(A.GEMS)) im(`gem_${n}`, g);
for (const t of Object.values(ITEMS)) if (t.grow) { im(`seed_${t.img}`, A.seed(t.c)); im(`tree_${t.img}`, A.tree(4, t.c, 5)); }
for (let s=0;s<4;s++) im(`tree_stage${s}`, A.tree(s, ITEMS[1].c));
for (const [n, l] of Object.entries(A.SKINS)) png(`${OUT}/ui/panel_${n}.png`, l.w, l.h, l.d);
for (const [n, u] of Object.entries(A.UI)) if (typeof u === 'function') { fs.writeFileSync(`${OUT}/ui/${n}.svg`, u(false)); fs.writeFileSync(`${OUT}/ui/${n}_selected.svg`, u(true)); } else fs.writeFileSync(`${OUT}/ui/${n}.svg`, u);

// single-file pages: the game and the rig editor
const src = f => fs.readFileSync(`${__dirname}/${f}`, 'utf8');
for (const [o, f] of [['index.html','game.html'],['rig.html','viewer.html']]) fs.writeFileSync(`${OUT}/${o}`, src(f).replace('/*FONT*/', () => fs.readFileSync(`${__dirname}/pixel.ttf`).toString('base64')).replace('/*RIG*/', () => src('rig.js')).replace('/*ART*/', () => src('art.js')).replace('/*SIM*/', () => src('sim.js')));
