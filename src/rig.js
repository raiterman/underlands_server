// Underlands rig: parts, bones, animations and a RotSprite-style pixel renderer.
// Works in both Node (require) and the browser (global RIG).
(function (root) {
const PAL = { o:'#5c3a10', n:'#744408', d:'#a06018', e:'#e88428', l:'#fca84c', k:'#0a0604', g:'#8c9498', u:'#94a8a8', w:'#f0fcfc', y:'#f4c020', Y:'#fff29c', q:'#b0740c', r:'#e02c4c', s:'#5a6878', v:'#d4e4f0', R:'#ff8c98', x:'#981634' };

// Each part is drawn in the coordinates of the original sprite: y = first row, strings start at x = 0.
const PARTS = {
  head: { bone:'head', y:1, rows:[
    '......oooooooo.......',
    '.....odeeeeeddo......',
    '....odelllleeedo.....',
    '....oelllllleeedo....',
    '...odellllllleedn....',
    '...odellleeleeedno...',
    '...oellledelleedo....',
    '...oellledelleeeo....',
    '..odelllleelleeeo....',
    '..odlleddelllledo....',
    '...odlleeeeeleedo....',
    '....odeeeeeeeedo.....',
    '....odellleedno......',
    '.....odeeeedn........',
    '.....onnnnnn.........'] },
  ear: { bone:'ear', y:7, rows:[
    '................elo..',
    '................eno..',
    '................ndo..',
    '................do...'] },
  eyes_open: { bone:'head', y:6, rows:[
    '...ooooo..oono.......',
    '....kgkg..kgkg.......',
    '....kkkw..kkkw.......',
    '....kkd...kkdd.......'] },
  eyes_closed: { bone:'head', y:6, rows:[
    '...ooooo..oono.......',
    '.....................',
    '....oooo..oooo.......'] },
  eyes_hurt: { bone:'head', y:7, rows:[
    '....oo.....oo........',
    '......o...o..........',
    '....oo.....oo........'] },
  mouth_neutral: { bone:'head', y:11, rows:[
    '..........dn.........',
    '......nnnnd..........'] },
  mouth_open: { bone:'head', y:11, rows:[
    '......oooo...........',
    '.....okkkko..........',
    '......oooo...........'] },
  mouth_smile: { bone:'head', y:11, rows:[
    '.....n....n..........',
    '......nnnn...........'] },
  torso: { bone:'torso', y:14, rows:[
    '.......dddddddo......',
    '......ddddddeeo......',
    '.....dddddddeeeo.....',
    '.....neeeeeeeleo.....',
    '.....nellllllled.....',
    '.....nelllllllen.....',
    '.....nelllllleeo.....',
    '......nellllledo.....',
    '......nelelledn......',
    '......nelllledo......',
    '......oeeeeeeo.......'] },
  pelvis: { bone:'pelvis', y:24, rows:[
    '......ouuuuuuuuo.....',
    '......ouwuwwwwuo.....',
    '.......wuoouwwu......'] },
  arm_l: { bone:'arm_l', y:16, rows:[
    '....ooo..............',
    '...odeeo.............',
    '...oeeeo.............',
    '...oeeo..............',
    '....ee...............'] },
  forearm_l: { bone:'forearm_l', y:19, rows:[
    '...oee...............',
    '...oeeo..............',
    '...nedo..............',
    '....ll...............'] },
  hand_l: { bone:'hand_l', y:22, rows:[
    '..oello..............',
    '..neleo..............',
    '..odedo..............',
    '...ono...............'] },
  arm_r: { bone:'arm_r', y:14, rows:[
    '...............oo....',
    '..............elen...',
    '..............elleo..',
    '..............eeleo..',
    '...............delo..',
    '................deo..',
    '.................e...'] },
  forearm_r: { bone:'forearm_r', y:19, rows:[
    '................delo.',
    '................nelo.',
    '................ndeo.',
    '.................ll..'] },
  hand_r: { bone:'hand_r', y:22, rows:[
    '...............oelldo',
    '...............ndeleo',
    '...............ooeedo',
    '.................ooo.'] },
  thigh_l: { bone:'thigh_l', y:25, rows:[
    '.......uu............',
    '......nuuo...........',
    '.....oduuo...........',
    '.....oelln...........',
    '......ee.............'] },
  shin_l: { bone:'shin_l', y:28, rows:[
    '.......ll............',
    '....odeedo...........',
    '......den............'] },
  foot_l: { bone:'foot_l', y:30, rows:[
    '...onnden............',
    '..oellleo............',
    '..nedeedn............',
    '..ooooooo............'] },
  thigh_r: { bone:'thigh_r', y:25, rows:[
    '............uuu......',
    '...........ouuuo.....',
    '...........ouulo.....',
    '...........odlleo....',
    '.............eee.....'] },
  shin_r: { bone:'shin_r', y:28, rows:[
    '..............ll.....',
    '............odeen....',
    '..............ndeo...'] },
  foot_r: { bone:'foot_r', y:30, rows:[
    '............onndeo...',
    '...........oelllen...',
    '...........oedeedo...',
    '...........ooooooo...'] },
};

// ---------- wearables: pose.wear = { hand, head, back } ----------
// golden pickaxe: curved head across the end of a diagonal handle, gripped by the front hand
const pickRows = (() => {
  const N = 18, f = (x, y) => { const X = x-1, Y = y-1, r = Math.hypot(X-12, Y-12), k = Math.abs(X-Y);
    if (X < 12 && Y < 12 && k < 10.5 && Math.abs(r-12.2) < 1.9-k*.12) return r > 13 ? 'Y' : r > 11.6 ? 'y' : 'q';
    return X>=4 && Y>=4 && X<16 && Y<16 && k<=1 && X+Y<31 ? (X>Y ? 'e' : X===Y ? 'd' : 'n') : null; };
  return Array.from({ length:N }, (_, y) => Array.from({ length:N }, (_, x) => f(x,y) || (f(x-1,y)||f(x+1,y)||f(x,y-1)||f(x,y+1) ? 'o' : '.')).join(''));
})();
// a fan of overlapping feathers around the shoulder joint
function wingRows(W, H, px, py, dir, k) {
  const F = [21,20,18,15.5,12.5,9].map((len, i) => [(-58+i*17)*Math.PI/180, len*k]);
  const f = (x, y) => { let c = null; const u = (x+.5-px)*dir, v = y+.5-py;
    for (const [a, len] of F) { const t = Math.max(0, Math.min(len, u*Math.cos(a)+v*Math.sin(a))), side = -u*Math.sin(a)+v*Math.cos(a), d = Math.hypot(u-t*Math.cos(a), v-t*Math.sin(a)); if (d < 1.2+1.5*Math.min(1, t/8)) c = side > .9 && t > 6 ? 'u' : t > len-2.5 ? 'v' : 'w'; }
    return c; };
  return Array.from({ length:H }, (_, y) => Array.from({ length:W }, (_, x) => f(x,y) || (f(x-1,y)||f(x+1,y)||f(x,y-1)||f(x,y+1) ? 's' : '.')).join(''));
}
Object.assign(PARTS, {
  pickaxe: { bone:'hand_l', y:10, ox:-9, rows:pickRows },
  // sized to wrap the whole skull, rim resting just above the brows
  crown: { bone:'head', y:-6, rows:[
    '...o.....o.....o','..oYo...oYo...oYo','..oyo...oyo...oyo','..oYyo.oYyyo.oyqo','..oYyyoYyyyyoyyqo','..oYyyyyyyyyyyyqo',
    '..oYyrryyrryyrrqo','..oYyrryyrryyrrqo','..oyyyyyyyyyyyyqo','..oqqqqqqqqqqqqqo','...ooooooooooooo'] },
  cap: { bone:'head', y:-2, ox:-2, rows:[
    '........ooooooo','......ooRRrrrrroo','.....oRRrrrrrrrrxo','.....oRrrrrrrrrrrxo','....orrrrrrrrrrrrxxo','.ooorrrrrrrrrrrrrxxo','orrrxxxxxxxxxxxxxxxo','.oooooooooooooooooo'] },
  shades: { bone:'head', y:6, rows:['..kkkkkkkkkkkkkkk','...kwgkkk.kwgkkk','...kgkkkk.kgkkkk','....kkkk...kkkk'] },
  wing_near: { bone:'torso', y:-6, ox:12, piv:[15,18], rows:wingRows(30, 36, 3, 24, 1, 1) },
  wing_far: { bone:'torso', y:-6, ox:-18, piv:[7,18], flip:true, rows:wingRows(30, 36, 25, 24, -1, .72) },
});

// name, parent, x, y  (setup-pose joint position in sprite pixels, y down)
const BONES = [
  ['root', null, 10.5, 34],
  ['pelvis', 'root', 10.5, 25],
  ['torso', 'pelvis', 10.5, 24],
  ['head', 'torso', 10, 15],
  ['ear', 'head', 16, 9.5],
  ['arm_l', 'torso', 5, 17.5],
  ['forearm_l', 'arm_l', 5, 20],
  ['hand_l', 'forearm_l', 5, 22],
  ['arm_r', 'torso', 16.3, 17],
  ['forearm_r', 'arm_r', 17.8, 20],
  ['hand_r', 'forearm_r', 18, 22],
  ['thigh_l', 'pelvis', 8, 26],
  ['shin_l', 'thigh_l', 7.6, 29],
  ['foot_l', 'shin_l', 7.5, 30.7],
  ['thigh_r', 'pelvis', 13.5, 26],
  ['shin_r', 'thigh_r', 14.8, 29],
  ['foot_r', 'shin_r', 15.8, 30.7],
].map(([name, parent, x, y]) => ({ name, parent, x, y }));
const B = Object.fromEntries(BONES.map(b => [b.name, b]));

// back to front
const SLOTS = [
  ['hand_l'], ['forearm_l'], ['arm_l'],
  ['shin_l'], ['foot_l'], ['thigh_l'],
  ['shin_r'], ['foot_r'], ['thigh_r'],
  ['torso'], ['pelvis'], ['ear'], ['head'],
  ['mouth', { neutral:'mouth_neutral', open:'mouth_open', smile:'mouth_smile' }, 'neutral'],
  ['eyes', { open:'eyes_open', closed:'eyes_closed', hurt:'eyes_hurt' }, 'open'],
  ['forearm_r'], ['arm_r'], ['hand_r'],
].map(([name, variants, def]) => ({ name, variants, def }));

// ---------- maths ----------
const RAD = Math.PI / 180;
const mul = (m, n) => [m[0]*n[0]+m[2]*n[1], m[1]*n[0]+m[3]*n[1], m[0]*n[2]+m[2]*n[3], m[1]*n[2]+m[3]*n[3],
  m[0]*n[4]+m[2]*n[5]+m[4], m[1]*n[4]+m[3]*n[5]+m[5]];
const apply = (m, x, y) => [m[0]*x+m[2]*y+m[4], m[1]*x+m[3]*y+m[5]];
const inv = m => { const d = m[0]*m[3]-m[1]*m[2]; return [m[3]/d, -m[1]/d, -m[2]/d, m[0]/d, (m[2]*m[5]-m[3]*m[4])/d, (m[1]*m[4]-m[0]*m[5])/d]; };
const norm = a => { a %= 360; return a > 180 ? a - 360 : a < -180 ? a + 360 : a; };

// pose = { bone: { r, x, y } } ; positive r = clockwise on screen
function world(pose) {
  const W = {};
  for (const b of BONES) {
    const p = pose[b.name] || {}, par = b.parent && B[b.parent];
    const a = (p.r || 0) * RAD, c = Math.cos(a), s = Math.sin(a);
    const L = [c, s, -s, c, b.x - (par ? par.x : 0) + (p.x || 0), b.y - (par ? par.y : 0) + (p.y || 0)];
    W[b.name] = par ? mul(W[b.parent], L) : L;
  }
  return W;
}

// Two-bone leg IK. target = ankle position in root space (sprite pixels); foot = world rotation of the foot.
function legIK(pose, side, target, footRot) {
  const T = 'thigh_' + side, S = 'shin_' + side, F = 'foot_' + side;
  const h = B[T], k = B[S], f = B[F];
  const wp = world(pose), pw = wp.pelvis;
  const [hx, hy] = apply(pw, h.x - B.pelvis.x, h.y - B.pelvis.y);
  const l1 = Math.hypot(k.x-h.x, k.y-h.y), l2 = Math.hypot(f.x-k.x, f.y-k.y);
  const dx = target[0]-hx, dy = target[1]-hy, D = Math.hypot(dx, dy);
  const d = Math.min(l1+l2-.001, Math.max(Math.abs(l1-l2)+.001, D));
  const base = Math.atan2(dy, dx);
  const off = Math.acos(Math.max(-1, Math.min(1, (l1*l1+d*d-l2*l2)/(2*l1*d))));
  const a1 = base + off;                          // knee points left, the way the character faces
  const kx = hx+l1*Math.cos(a1), ky = hy+l1*Math.sin(a1);
  const a2 = Math.atan2(hy+dy/D*d-ky, hx+dx/D*d-kx);
  const pr = Math.atan2(pw[1], pw[0]) / RAD;
  const w1 = (a1 - Math.atan2(k.y-h.y, k.x-h.x)) / RAD;
  const w2 = (a2 - Math.atan2(f.y-k.y, f.x-k.x)) / RAD;
  pose[T] = { r: norm(w1 - pr) };
  pose[S] = { r: norm(w2 - w1) };
  pose[F] = { r: norm(footRot - w2) };
  // whatever the short legs cannot reach is taken up at the ankle
  const m = inv(world(pose)[S]);
  const q = apply(m, target[0], target[1]);
  pose[F].x = q[0] - (f.x-k.x); pose[F].y = q[1] - (f.y-k.y);
}
// planted feet, offsets from the setup pose
function solveFeet(pose, l = [0,0,0], r = [0,0,0]) {
  legIK(pose, 'l', [B.foot_l.x+l[0], B.foot_l.y+l[1]], l[2]);
  legIK(pose, 'r', [B.foot_r.x+r[0], B.foot_r.y+r[1]], r[2]);
}

// ---------- animations ----------
const TAU = Math.PI*2, sin = t => Math.sin(TAU*t), cos = t => Math.cos(TAU*t);
// piecewise keys [[t, v], ...] with smooth easing
function K(t, keys) {
  if (t <= keys[0][0]) return keys[0][1];
  for (let i = 1; i < keys.length; i++) if (t <= keys[i][0]) {
    const [a, va] = keys[i-1], [b, vb] = keys[i]; let u = (t-a)/(b-a); u = u*u*(3-2*u); return va+(vb-va)*u;
  }
  return keys[keys.length-1][1];
}
function stride(t, amp, lift, push, land) {
  const s = Math.max(0, -sin(t));
  return [-amp*cos(t), -lift*s, t%1 > .5 && t%1 < .8 ? -push*s : t%1 >= .8 ? land*s : 0];
}
const ANIM_DEFS = {
  idle: { fps:8, n:16, loop:true, f(t) {
    const b = (1-cos(t))/2, p = { torso:{ y:Math.round(b) },
      arm_l:{ r:-4*b }, arm_r:{ r:4*b }, ear:{ r: t>.56&&t<.66 ? -12 : 0 } };
    feet(p); p.eyes = t>.8&&t<.9 ? 'closed' : 'open'; return p; } },
  walk: { fps:12, n:8, loop:true, f(t) {
    const c = cos(t), p = { pelvis:{ y:1.1*Math.abs(c) }, torso:{ r:-3 }, head:{ r:3, y:-.4*Math.abs(sin(t)) },
      arm_r:{ r:-34*c }, forearm_r:{ r:14-10*c }, arm_l:{ r:34*c }, forearm_l:{ r:14+10*c }, ear:{ r:5*sin(2*t) } };
    feet(p, stride(t+.5, 3, 2, 25, 14), stride(t, 3, 2, 25, 14)); return p; } },
  run: { fps:14, n:8, loop:true, f(t) {
    const c = cos(t), p = { pelvis:{ y:-1.2*Math.abs(sin(t))+1, r:-4 }, torso:{ r:-12 }, head:{ r:10 },
      arm_r:{ r:10-55*c }, forearm_r:{ r:70 }, arm_l:{ r:10+55*c }, forearm_l:{ r:70 }, ear:{ r:12+8*sin(2*t) } };
    feet(p, stride(t+.5, 4.6, 3.4, 55, 18), stride(t, 4.6, 3.4, 55, 18)); return p; } },
  jump: { fps:12, n:14, loop:false, f(t) {
    const h = -K(t, [[.18,0],[.45,13],[.55,13],[.78,0]]), air = h < -.5;
    const sq = K(t, [[0,0],[.15,2.2],[.25,0],[.76,0],[.85,2.2],[1,0]]);
    const up = K(t, [[0,0],[.15,-35],[.32,120],[.6,100],[.8,-20],[1,0]]);
    const p = { root:{ y:h }, pelvis:{ y:sq }, torso:{ r:-3*sq, y:sq*.3 }, head:{ r:3*sq },
      arm_r:{ r:-up }, arm_l:{ r:up }, forearm_r:{ r:air?-15:10 }, forearm_l:{ r:air?15:10 }, ear:{ r:K(t,[[.2,0],[.35,18],[.65,-18],[.9,0]]) } };
    const k = K(t, [[.2,0],[.42,1],[.6,1],[.76,0]]);
    feet(p, [-1.5*k,-1.6*k,-18*k], [1*k,-.6*k,-28*k]); p.mouth = air ? 'open' : 'neutral'; return p; } },
  punch: { fps:14, n:10, loop:false, f(t) {
    const a = K(t, [[0,0],[.25,-55],[.42,92],[.62,92],[1,0]]), f = K(t, [[0,0],[.25,105],[.42,0],[.62,0],[1,0]]);
    const l = K(t, [[0,0],[.25,5],[.42,-15],[.62,-15],[1,0]]), x = K(t, [[0,0],[.25,1],[.42,-2],[.62,-2],[1,0]]);
    const p = { pelvis:{ x, y:Math.abs(x)*.4 }, torso:{ r:l }, head:{ r:-l*.8 }, arm_r:{ r:a, x:K(t,[[.25,0],[.42,-7],[.62,-7],[1,0]]) }, forearm_r:{ r:f },
      arm_l:{ r:-l*2 }, forearm_l:{ r:Math.abs(l)*4 }, ear:{ r:-l } };
    feet(p, [K(t,[[.25,0],[.42,-3],[.62,-3],[1,0]]),0,0]); p.mouth = t>.3&&t<.7 ? 'open' : 'neutral'; return p; } },
  wave: { fps:10, n:16, loop:true, f(t) {
    const w = sin(t*2), p = { torso:{ r:-2 }, head:{ r:-3+2*w }, arm_r:{ r:-128+6*w }, forearm_r:{ r:-24+26*w }, hand_r:{ r:12*w }, arm_l:{ r:-3*w } };
    feet(p); p.mouth = 'smile'; p.eyes = t>.45&&t<.56 ? 'closed' : 'open'; return p; } },
  hurt: { fps:12, n:7, loop:false, f(t) {
    const k = K(t, [[0,0],[.17,1],[.45,.9],[1,0]]);
    const p = { pelvis:{ x:2*k, y:.8*k }, torso:{ r:14*k }, head:{ r:10*k }, arm_r:{ r:48*k }, forearm_r:{ r:25*k }, arm_l:{ r:62*k }, forearm_l:{ r:20*k }, ear:{ r:-15*k } };
    feet(p, [0,0,0], [1.5*k,0,0]); if (k > .3) { p.eyes = 'hurt'; p.mouth = 'open'; } return p; } },
  death: { fps:12, n:16, loop:false, f(t) {
    const r = K(t, [[.12,0],[.5,90],[.6,84],[.7,90]]), k = r/90;
    const p = { root:{ r, y:-9*k, x:-10*k }, torso:{ r:K(t,[[0,0],[.12,10],[.5,0]]) }, head:{ r:K(t,[[0,0],[.12,12],[.5,-6],[.62,6],[.72,0]]) },
      arm_r:{ r:K(t,[[0,0],[.15,50],[.4,80],[.62,0]]) }, arm_l:{ r:K(t,[[0,0],[.15,60],[.4,100],[.66,24]]) } };
    const f = K(t, [[.1,0],[.35,1],[.62,0]]);
    feet(p, [-3*f,-2*f,20*f], [-2*f,-1*f,15*f]); 
    p.eyes = t < .5 ? 'hurt' : 'closed'; p.mouth = t < .6 ? 'open' : 'neutral'; return p; } },
};
// IK targets live in root space at rest, so solve legs with an un-moved root, then restore it.
function feet(p, l, r) { const saved = p.root; delete p.root; solveFeet(p, l, r); if (saved) p.root = saved; }

const ANIMS = {};
for (const [name, d] of Object.entries(ANIM_DEFS)) {
  const frames = [];
  for (let i = 0; i < d.n; i++) frames.push(d.f(d.loop ? i/d.n : i/(d.n-1)));
  ANIMS[name] = { fps:d.fps, loop:d.loop, frames };
}

// ---------- renderer (EPX x8 upscale, then point sampling = clean rotated pixels) ----------
const hex = h => [1,3,5].map(i => parseInt(h.substr(i, 2), 16));
const KEYS = Object.keys(PAL), RGB = KEYS.map(k => hex(PAL[k]));
// clothes recolour the body parts they cover, so they follow every pose exactly
const TINTS = {
  red:{ o:'#4a0c18', n:'#7c1428', d:'#a81c34', e:'#d8304c', l:'#f45468' }, blue:{ o:'#101c44', n:'#1c3474', d:'#244894', e:'#3464bc', l:'#5488dc' },
  jeans:{ o:'#141c30', n:'#1c2c50', d:'#28406c', e:'#345890', l:'#4c74b0', u:'#284470', w:'#4468a0' }, boots:{ o:'#140c08', n:'#2c1c14', d:'#3c281c', e:'#543828', l:'#7c5840' },
};
for (const t in TINTS) TINTS[t] = KEYS.map(k => hex(TINTS[t][k] || PAL[k]));
const IMG = {};
for (const [name, p] of Object.entries(PARTS)) {
  let x0 = 99, x1 = -1;
  for (const r of p.rows) for (let x = 0; x < r.length; x++) if (r[x] !== '.') { x0 = Math.min(x0, x); x1 = Math.max(x1, x); }
  const w = x1-x0+1, h = p.rows.length, a = new Uint8Array(w*h);
  p.rows.forEach((r, y) => { for (let x = 0; x < w; x++) { const c = r[x0+x]; if (c && c !== '.') a[y*w+x] = KEYS.indexOf(c)+1; } });
  let b = a, W = w, H = h;
  for (let n = 0; n < 3; n++) {
    const o = new Uint8Array(W*H*4), at = (x, y) => x<0||y<0||x>=W||y>=H ? 0 : b[y*W+x];
    for (let y = 0; y < H; y++) for (let x = 0; x < W; x++) {
      const P = at(x,y), A = at(x,y-1), R = at(x+1,y), C = at(x-1,y), D = at(x,y+1), i = y*2*W*2+x*2;
      o[i] = C===A&&C!==D&&A!==R ? A : P; o[i+1] = A===R&&A!==C&&R!==D ? R : P;
      o[i+W*2] = D===C&&D!==R&&C!==A ? C : P; o[i+W*2+1] = R===D&&R!==A&&D!==C ? D : P;
    }
    b = o; W *= 2; H *= 2;
  }
  IMG[name] = { bone:p.bone, x:x0+(p.ox||0), y:p.y, w, h, base:a, big:b, W, H, piv:p.piv, dir:p.flip ? -1 : 1 };
}
const partFor = (slot, pose) => slot.variants ? slot.variants[pose[slot.name] || slot.def] : slot.name;

// Draw into RGBA buffer. ox, oy = where the root (between the feet, on the ground) lands.
function render(pose, buf, w, h, ox, oy, flip, hit) {
  const M = world(pose), rx = B.root.x, ry = B.root.y;
  const wear = pose.wear || {}, list = [], tint = wear.tint || {};
  if (wear.back === 'wings') list.push('wing_far', 'wing_near');
  for (const s of SLOTS) { if (s.name === 'hand_l' && wear.hand) list.push(wear.hand); list.push(partFor(s, pose)); if (s.name === 'eyes') { if (wear.face) list.push(wear.face); if (wear.head) list.push(wear.head); } }
  for (const name of list) {
    if (pose.only && !pose.only.includes(name)) continue;
    const im = IMG[name], b = B[im.bone], pal = TINTS[tint[name]] || RGB;
    let m = mul([1,0,0,1,ox-rx,oy-ry], mul(M[im.bone], [1,0,0,1,-b.x,-b.y]));
    if (im.piv && pose.flap) { const a = pose.flap*im.dir*RAD, c = Math.cos(a), q = Math.sin(a); m = mul(m, mul([c,q,-q,c,im.piv[0],im.piv[1]], [1,0,0,1,-im.piv[0],-im.piv[1]])); }
    const iv = inv(m);
    let X0=1e9, X1=-1e9, Y0=1e9, Y1=-1e9;
    for (const [cx, cy] of [[im.x,im.y],[im.x+im.w,im.y],[im.x,im.y+im.h],[im.x+im.w,im.y+im.h]]) {
      const q = apply(m, cx, cy); X0=Math.min(X0,q[0]); X1=Math.max(X1,q[0]); Y0=Math.min(Y0,q[1]); Y1=Math.max(Y1,q[1]);
    }
    for (let y = Math.max(0, Math.floor(Y0)); y < Math.min(h, Math.ceil(Y1)); y++)
      for (let x = Math.max(0, Math.floor(X0)); x < Math.min(w, Math.ceil(X1)); x++) {
        const q = apply(iv, x+.5, y+.5), u = Math.floor((q[0]-im.x)*8+1e-6), v = Math.floor((q[1]-im.y)*8+1e-6);
        if (u<0||v<0||u>=im.W||v>=im.H) continue;
        const c = im.big[v*im.W+u]; if (!c) continue;
        const i = y*w + (flip ? w-1-x : x), j = i*4;
        buf[j]=pal[c-1][0]; buf[j+1]=pal[c-1][1]; buf[j+2]=pal[c-1][2]; buf[j+3]=255;
        if (hit) hit[i] = im.bone;
      }
  }
  return M;
}
const api = { PAL, RGB, PARTS, BONES, B, SLOTS, ANIMS, TINTS, IMG, world, apply, inv, render, feet, partFor };
if (typeof module !== 'undefined') module.exports = api; else root.RIG = api;
})(this);
