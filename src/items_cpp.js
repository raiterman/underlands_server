// Pack items, clothes and panel skins of the C++ game:  node src/items_cpp.js
// Replaces those sprites inside cpp/assets/atlas.* (everything else stays) and writes cpp/src/gear_data.hpp.
const fs = require('fs'), path = require('path'), A = require('./art.js');
const OUT = path.join(__dirname, '..', 'cpp'), T = 32;
const hex = h => [1,3,5,7].map(i => h.length > i ? parseInt(h.substr(i, 2), 16) : 255);
const img = (w, h, f) => { const d = new Uint8ClampedArray(w*h*4); for (let y=0;y<h;y++) for (let x=0;x<w;x++) { const c = f(x, y); if (c) d.set(hex(c), (y*w+x)*4); } return { w, h, d }; };
const rows = (r, pal) => img(Math.max(...r.map(s => s.length)), r.length, (x, y) => pal[r[y][x]]);
const half = i => { const w = i.w/2, h = i.h/2, d = new Uint8ClampedArray(w*h*4); for (let y=0;y<h;y++) for (let x=0;x<w;x++) for (let c=0;c<4;c++) d[(y*w+x)*4+c] = i.d[(y*2*i.w+x*2)*4+c]; return { w, h, d }; };
const NEW = {}, D2 = Math.hypot;

// ---------- blocks ----------
const M = T-1, near = (x, y) => Math.min(x, y, M-x, M-y), cut = (x, y, n) => Math.min(x, M-x)+Math.min(y, M-y) < n;
const tile = (o, f) => img(T, T, (x, y) => cut(x, y, 2) ? null : near(x, y) === 0 || cut(x, y, 3) ? o : f(x, y));
// a square-cut stone: flat table in the middle, four bevels that catch the light differently
const jewel = p => tile(p.o, (x, y) => {
  const l = Math.min(x, M-x)+Math.min(y, M-y), d = Math.min(near(x, y), (l-3)*.75);
  if (d < 2) return p.rim;
  if (d >= 9) { const s = x+y; return d < 10 ? p.edge : s > 24 && s < 28 || s === 30 ? p.shine : s < 34 ? p.t1 : p.t2; }
  const diag = (l-3)*.75 < near(x, y), up = y < M-y, left = x < M-x;
  if (diag) return up ? left ? p.shine : p.l2 : left ? p.d1 : p.d2;
  const v = Math.min(y, M-y) <= Math.min(x, M-x); return v ? up ? p.l1 : p.d2 : left ? p.l2 : p.d1; });
NEW.t_emerald_blk = jewel({ o:'#0b5a34', rim:'#1c9858', edge:'#d0ffe0', shine:'#f0fff4', t1:'#4ce890', t2:'#30d078', l1:'#a0ffc4', l2:'#68f0a4', d1:'#22b264', d2:'#168a4c' });
NEW.t_sapphire_blk = jewel({ o:'#14307c', rim:'#2858c4', edge:'#d4e8ff', shine:'#f4faff', t1:'#58a4ff', t2:'#3c84f0', l1:'#acd4ff', l2:'#78b8ff', d1:'#2c68d8', d2:'#1c4cb0' });
// glass tubes bent into a frame and a bolt
NEW.t_neon_blk = tile('#2c1c58', (x, y) => {
  const r = Math.hypot(Math.max(0, Math.abs(x-15.5)-6), Math.max(0, Math.abs(y-15.5)-6)), t = Math.abs(r-4.5);
  const bolt = (a, b) => { const s = ['.....####','....####.','...####..','..####...','.#######.','#######..','...###...','..###....','.###.....','##.......']; return s[b]?.[a] === '#'; }, u = x-11, v = y-11;
  if (bolt(u, v)) return v < 4 ? '#fff4b0' : '#ffd83c';
  if (t < .8) return '#e8ffff'; if (t < 1.9) return x+y < 31 ? '#38e8ff' : '#ff58d4'; if (t < 2.9) return x+y < 31 ? '#2480a8' : '#8c2c88';
  if (near(x, y) === 1) return '#6c50b0'; return (x+y)%8 === 0 ? '#4c3490' : '#3c2878'; });
// gilded frame around buttoned velvet, with a crown
const CROWN = ['..y....y....y.','.yhy..yhy..yhy','.yyy..yyy..yyy','.yhyy.yhy.yyhy','.yyhyyyhyyyhyy','.yyyhyyyyyhyyy','.yryyybyyyyryy','.yyyyyyyyyyyyy','.dddddddddddd.'];
NEW.t_royal_blk = tile('#8a5410', (x, y) => { const n = near(x, y);
  if (n < 6) { const cx = Math.min(x, M-x), cy = Math.min(y, M-y); if (Math.hypot(cx-3.5, cy-3.5) < 2.2) return cx+cy < 6 ? '#fff8d0' : cx+cy < 9 ? '#f04058' : '#a81c38'; return n === 1 ? '#fff0a0' : n === 5 ? '#a8680c' : n === 3 && (x+y)%4 < 2 ? '#c88414' : '#f0b828'; }
  const c = CROWN[y-11]?.[x-9]; if (c && c !== '.') return { y:'#ffd43c', h:'#fffbd0', d:'#c88414', r:'#ff5870', b:'#58b4ff' }[c];
  const a = (x+y)%8, b = (x-y+64)%8; return a === 0 && b === 0 ? '#ffd43c' : a === 0 || b === 0 ? '#94183c' : a+b < 7 ? '#d43c60' : '#bc2c50'; });
// wrapped sweet: a red and white swirl on pink
NEW.t_candy_blk = tile('#b03058', (x, y) => { const u = x-15.5, v = y-15.5, d = Math.hypot(u, v); if (near(x, y) === 1) return y === 1 || x === 1 ? '#fff0f6' : '#e87ca4';
  if (d < 12.4) { if (d > 11.2) return '#c42848'; if (u < -2 && v < -4 && d > 7.6 && d < 9.4) return '#ffffff'; const a = ((Math.atan2(v, u)/Math.PI*4 + d*.16)%2+2)%2; return d < 2.2 ? '#ffffff' : a < 1 ? (d > 9 ? '#dc3450' : '#f44c64') : (d > 9 ? '#f4dce4' : '#fffafc'); }
  return (x*3+y*5)%11 < 2 ? '#fff0a8' : (x+y*2)%13 < 1 ? '#a4e8ff' : '#ffb4d0'; });

// ---------- full-size door and lock ----------
NEW.t_lock = img(T, T, (x, y) => { const u = Math.abs(x-15.5), body = y >= 13 && y < 31 && x >= 3 && x < 29 && !((y === 13 || y === 30) && (x === 3 || x === 28));
  if (body) { if (y === 13 || y === 30 || x === 3 || x === 28) return '#6c4008'; const hole = Math.hypot(x-15.5, y-20) < 3 || y >= 20 && y < 27 && u < 1.6; if (hole) return y < 19 ? '#3c2004' : '#5c3408'; if (Math.hypot(x-15.5, y-20) < 4.2 || y >= 20 && y < 28 && u < 2.8) return '#b87810'; return y === 14 || x === 4 ? '#fff4a8' : y > 27 || x === 27 ? '#c88810' : y < 18 ? '#ffd850' : (y === 18 || y === 26) ? '#e0a020' : '#f8c428'; }
  const d = y < 9 ? Math.hypot(x-15.5, y-9) : u; if (y < 13 && d >= 4.5 && d < 9) return d < 5.5 || d >= 8 ? '#3c4858' : d < 6.6 ? '#a8b8c8' : x < 15 ? '#f4fcff' : '#c8d8e4'; return null; });
const doorway = (frame, p) => img(T, T, (x, y) => { const u = Math.abs(x-15.5), top = y < 12 ? Math.hypot(u, (y-12)*1.15) : u; if (top >= 13.6 || y > 31) return null; if (top >= 12.6) return frame.o; if (top >= 9.8) return (y > 11 ? (y%7 === 0) : ((Math.atan2(y-12, x-15.5)*9+90)|0)%5 === 0) ? frame.d : top > 11.6 ? frame.l : frame.m; return top >= 8.9 ? frame.o : p(x, y, u, top); });
NEW.t_door = doorway({ o:'#4c2c10', l:'#fffaf0', m:'#e8dcc4', d:'#b8a488' }, (x, y, u, d) => y > 4 && y < 12 && d < 6.6 ? u < .9 ? '#8c5828' : x+y === 21 || x+y === 22 ? '#f4ffff' : '#8cd0f0' : Math.hypot(x-21, y-20) < 1.6 ? (y < 20 ? '#fff4a8' : '#d89818') : u < .9 ? '#8c5828' : (y === 14 || y === 28) && u > 2 && u < 8 || y > 14 && y < 28 && (u > 6.8 && u < 7.8 || u > 2 && u < 3) ? '#a86c38' : x%5 === 2 ? '#c88c50' : '#d89c5c');
NEW.t_entrance = doorway({ o:'#1c2848', l:'#d4e4f8', m:'#94a8c8', d:'#5c7098' }, (x, y, u, d) => { const w = Math.hypot(x-15.5, y-17), a = Math.atan2(y-17, x-15.5)+w*.55, k = ((a/Math.PI*1.5)%1+1)%1; return w < 2 ? '#ffffff' : w < 3.4 ? '#c8f8ff' : k < .3 ? '#8cecff' : k < .6 ? '#3cb0f0' : w > 9 ? '#1c4c9c' : '#2874cc'; });

// ---------- platforms, wall papers, wheel, music box ----------
const beam = (o, l, m, d, extra) => img(T, T, (x, y) => { if (y > 12) return null; const e = extra(x, y); if (e !== undefined) return e; return y === 0 ? o : y === 1 ? l : y < 6 ? m : y === 6 ? d : y === 7 ? o : null; });
NEW.t_platform = beam('#4c2c10','#e8b470','#bd8240','#8c5828', (x, y) => y > 0 && y < 7 && x%16 === 15 ? '#5a3413' : y > 0 && y < 7 && x%16 === 0 && y > 1 ? '#d09850' : (y === 3 || y === 4) && x%16 === 3 ? '#5a3413' : y === 4 && x%16 > 6 && x%16 < 12 ? '#a06c34' : y > 7 && (x > 3 && x < 8 || x > 23 && x < 28) ? (y === 12 || x === 4 || x === 7 || x === 24 || x === 27 ? '#4c2c10' : '#8c5828') : undefined);
NEW.t_gold_platform = beam('#6c3c08','#fffbd0','#f8c428','#c07c10', (x, y) => { const u = x%16; if (y > 1 && y < 6) { const d = Math.abs(u-7.5)+Math.abs(y-3.5); if (d < 2) return y < 4 ? '#ff7088' : '#d82848'; if (d < 3) return '#a86008'; if (u === 0 || u === 15) return '#c07c10'; } if (y > 7) { const h = Math.sqrt(Math.max(0, 9-(u-7.5)**2/6)) ; return y-8 < h ? (y-7 >= h ? '#6c3c08' : y === 8 ? '#fff4a8' : '#e0a020') : null; } });
NEW.t_bank_platform = beam('#142840','#d4ecff','#6c98c8','#40648c', (x, y) => { const u = x%16; if (y > 1 && y < 6) { if ((u === 2 || u === 13) && (y === 3 || y === 4)) return y === 3 ? '#f4fcff' : '#24405c'; if (u > 5 && u < 10 && y === 3) return '#78ffa8'; if (u > 5 && u < 10 && y === 4) return '#28b468'; } if (y > 7) { const v = Math.abs(u-7.5); return y < 12 && v > y-6 && v < y-3 ? '#40648c' : null; } });
const FLEUR = ['.....g.....','....gGg....','....gGg....','.gg.gGg.gg.','gGGggGggGGg','gG.gGGGg.Gg','.g..gGg..g.','...gGGGg...','....gGg....','...gg.gg...'];
NEW.t_velvet = img(T, T, (x, y) => { const at = (a, b) => FLEUR[b]?.[a], c = at((x+27)%T-0, (y+27)%T-0) , e = at((x+11)%T, (y+11)%T), k = [c, e].find(v => v === 'g' || v === 'G'); if (k) return k === 'G' ? '#c89030' : '#8c5c20'; const a = (x+y)%T, b = (x-y+T)%T; return a === 0 || b === 0 ? '#64102c' : a < 2 || b < 2 ? '#a02848' : (x+y*3)%7 === 0 ? '#801c3c' : '#8c2040'; });
NEW.t_vault = img(T, T, (x, y) => { const u = x%16, v = y%16; if (u === 0 || v === 0) return '#182840'; if (u === 1 || v === 1) return '#5c7ca0'; if (u === 15 || v === 15) return '#24384c'; if ((u === 3 || u === 13) && (v === 3 || v === 13)) return '#88a8cc'; if ((u === 4 || u === 14) && (v === 4 || v === 14)) return '#24384c'; const w = Math.hypot(u-8, v-8); if ((x < 16) === (y < 16) && w < 4.4) return w > 3.4 ? '#24384c' : w < 1.3 ? '#a8c4e0' : (u === 8 || v === 8) ? '#88a8cc' : '#34506c'; return (u+v)%9 === 0 ? '#486488' : '#40587c'; });
const wheel = f => img(T, T, (x, y) => { const u = x-15.5, v = y-15.5, d = Math.hypot(u, v); if (d >= 16) return null; if (d >= 15) return '#4c2404'; if (d >= 13.2) return u+v < -8 ? '#fff4a8' : u+v > 8 ? '#b87410' : '#f0b828'; if (d >= 12.4) return '#4c2404'; const a = ((Math.atan2(v, u)/Math.PI/2+f/8)%1+1)%1*18, k = a|0; if (d >= 6.6) return Math.abs(a-k) < .09 && d > 8 ? '#f0c850' : k === 0 ? '#28b050' : k%2 ? '#e03044' : '#24242c'; if (d >= 5.6) return '#4c2404'; const q = ((Math.atan2(v, u)/Math.PI*2+f/2)%1+1)%1; return d < 1.8 ? '#fffbd0' : q < .25 ? '#fff0a0' : u+v < 0 ? '#f0b828' : '#b87410'; });
NEW.t_roulette = wheel(0); for (let f=0;f<8;f++) NEW['wheel_'+f] = wheel(f);
NEW.t_musicbox = img(T, T, (x, y) => { if (y < 12) { const c = ['..........gggg..........','........ggllmmgg........','.......glllmmmmmg.......','......gllmmddddmmg......','......glmmdkkkkdmg......','......gmmmdkkkkdmg......','......gmmmmddddmmg......','.......gmmmmmmmmg.......','........gmmmmmmg........','.........ggmmgg.........','...........gmg..........','...........gmg..........'][y]?.[x-4]; return { g:'#6c3c08', l:'#fff4a8', m:'#f0b828', d:'#a86008', k:'#3c1c04' }[c]; }
  if (x < 2 || x > 29 || y === 31 && (x < 4 || x > 27)) return null; const n = Math.min(x-2, 29-x, y-12, 31-y); if (n === 0) return '#3c1c08'; if (y > 12 && y < 15) return y === 13 ? '#e0a060' : '#a86430'; if (y === 15) return '#50280c'; const c = Math.hypot(x-10, y-22); if (c < 5) return c > 4 ? '#6c3c08' : c < 1.2 ? '#f0b828' : c > 2 && c < 3 ? '#4c4c5c' : '#24242c'; if (x > 17 && x < 27 && y > 17 && y < 27) return y === 18 || y === 26 || x === 18 || x === 26 ? '#6c3c08' : ['.......','...nnn.','...n.n.','...n.n.','.nnn.nn','.nn..nn','.......'][y-19]?.[x-19] === 'n' ? '#fff4a8' : '#2c6c8c'; return n === 1 ? '#c07c44' : (x*2+y*5)%13 === 0 ? '#80481c' : '#9c5c2c'; });
NEW.ui_note = rows(['..ooooo.','..owwwo.','..owowo.','..owowo.','oowowwo.','owwowwo.','owoooo..','ooo.....'], { o:'#1c3040', w:'#ffe45c' });

// seeds and trees of the farm blocks, in the same shape as every other plant
for (const [k, c] of [[28, ['#58c838','#2c781c','#a8f470']], [29, ['#ffd84a','#b0780c','#fff8b0']]]) { NEW['seed_'+k] = A.seed(c); for (let s=0;s<4;s++) NEW[`tree_${k}_${s}`] = half(A.tree(s, c, 0)); for (let n=2;n<6;n++) NEW[`ripe_${k}_${n}`] = half(A.tree(4, c, n)); }

// ---------- icons ----------
// A silhouette gets its outline and its light and dark edges by itself; `detail` paints on top.
const icon = (mask, [o, l, m, d], detail) => { const at = (x, y) => mask[y]?.[x] === '#', w = 18, h = mask.length+2;
  return img(w, h, (X, Y) => { const x = X-1, y = Y-1; if (!at(x, y)) return at(x-1,y)||at(x+1,y)||at(x,y-1)||at(x,y+1) ? o : null; return detail?.(x, y) || (!at(x, y-1) || !at(x-1, y) ? l : !at(x, y+1) || !at(x+1, y) ? d : m); }); };
const rep = (s, n) => Array(n).fill(s);
const SHIRT = ['....##....##....','..#####..#####..','.##############.',...rep('################', 2),'####.######.####','.##.########.##.',...rep('...##########...', 6)];
const collar = c => (x, y) => y === 2 && x > 5 && x < 10 ? c : null;
NEW.gear_206 = icon(SHIRT, ['#5c0c20','#ff8498','#e43c58','#b0243c'], collar('#b0243c'));
NEW.gear_207 = icon(SHIRT, ['#14285c','#84b4ff','#3c74dc','#2450a4'], collar('#2450a4'));
const HOOD = ['.....######.....','....########....','...##########...','.##############.',...rep('################', 2),...rep('###.########.###', 5),'....########....'];
NEW.gear_214 = icon(HOOD, ['#2c1454','#b88cf4','#8450d0','#5c34a0'], (x, y) => y > 0 && y < 4 && x > 5 && x < 10 ? '#3c2070' : y > 3 && y < 7 && (x === 6 || x === 9) ? '#ffffff' : y === 8 && x > 4 && x < 11 ? '#5c34a0' : y > 8 && y < 11 && x > 4 && x < 11 ? '#7040bc' : null);
const ARMOR = ['.####......####.','######....######',...rep('################', 2),'##.##########.##',...rep('...##########...', 5),...rep('....########....', 2)];
NEW.gear_215 = icon(ARMOR, ['#6c3c08','#fff4a8','#f4bc2c','#c07c10'], (x, y) => (x === 7 || x === 8) && (y === 4 || y === 5) ? (y === 4 && x === 7 ? '#d8f8ff' : '#38b0f0') : y === 7 && x > 2 && x < 13 || y === 9 && x > 3 && x < 12 ? '#c07c10' : (y === 8 || y === 10) && x > 4 && x < 9 ? '#fff4a8' : y === 1 && (x === 2 || x === 13) ? '#ffffff' : null);
const PANTS = [...rep('...##########...', 4),'..############..',...rep('..#####..#####..', 7)];
const trousers = (belt, buckle, seam) => (x, y) => y === 0 ? (x === 7 || x === 8 ? buckle : belt) : y === 5 && (x === 4 || x === 11) ? seam : y > 1 && y < 4 && (x === 5 || x === 10) ? seam : null;
NEW.gear_208 = icon(PANTS, ['#14204c','#8cb4e8','#4878c0','#2c5090'], trousers('#6c4020', '#f4cc48', '#a4c8f4'));
NEW.gear_216 = icon(PANTS, ['#6c3c08','#fff4a8','#f4bc2c','#c07c10'], trousers('#a86008', '#58d0ff', '#fffbe0'));
const BOOT = [...rep('...####...####..', 4),'..#####..#####..','.######.######..',...rep('#######.#######.', 2)];
NEW.gear_209 = icon(BOOT, ['#2c1408','#c08c58','#8c5830','#5c3418'], (x, y) => y === 7 ? '#2c1c14' : y === 0 ? '#d8b078' : (y === 2 || y === 4) && (x === 4 || x === 11) ? '#f0d8a8' : null);
NEW.gear_217 = icon(['...#.....#......','...##.#..##.#...',...BOOT], ['#5c1004','#ffb84c','#f0541c','#b02c0c'], (x, y) => y < 2 ? '#ffe45c' : y === 2 ? '#ffc030' : y === 9 ? '#4c1408' : y === 4 && (x === 4 || x === 11) || y === 6 && (x === 3 || x === 10) ? '#ffe45c' : null);

// ---------- clothes drawn on the body ----------
// [bone, x, y, rows, palette, pivot]; coordinates follow the character sheet, which faces left
const GOLD = { o:'#6c3c08', l:'#fff4a8', m:'#f4bc2c', d:'#c07c10', b:'#38b0f0', w:'#d8f8ff' };
const blade = []; for (let y=0;y<18;y++) { let s = ''; for (let x=0;x<18;x++) { const u = x-y; s += x > 14 && y > 14 ? (u === 0 ? 'p' : Math.abs(u) === 1 && x+y < 33 ? 'n' : '.') : x+y > 23 && x+y < 28 ? (Math.abs(u) < 6-(Math.abs(x+y-25.5) > 1 ? 1 : 0) ? (x+y < 26 ? 'l' : 'd') : Math.abs(u) === 6 && x+y > 24 && x+y < 27 ? 'n' : '.') : x+y >= 28 ? (u === 0 ? 'g' : u === 1 ? 'h' : Math.abs(u) === 2 || u === -1 ? 'n' : '.') : x+y < 2 ? 'o' : u === 0 ? 'w' : u === -1 ? 'c' : u === 1 ? 'a' : Math.abs(u) === 2 && x+y > 2 ? 'o' : '.'; } blade.push(s); }
const PICK = /"pickaxe", 7, -9, 10, 18, 18.*?"([^"]+)"/.exec(fs.readFileSync(OUT+'/src/rig_data.hpp', 'utf8'))[1], frost = []; for (let y=0;y<18;y++) { let s = ''; for (let x=0;x<18;x++) { const c = PICK[y*18+x]; s += c === '.' ? '.' : 'bcd'.includes(c) && x > 5 ? (((x+y)>>1)%3 === 0 ? 'r' : c === 'd' ? 'q' : 'w') : { a:'o', j:'i', k:'w', l:'e' }[c] || 'e'; } frost.push(s); }
const PARTS = {
  pirate:[3, -2, -7, ['.......ooooooooo.......','......oaaaaaaaaao......','.....oabbbwwwbbbao.....','.....obbbwwwwwbbbo.....','....oabbbwowowbbbao....','.ooooabbbbwwwbbbbaoooo.','oabbbbbbbwbwbwbbbbbbbao','ogabbbbbbbbbbbbbbbbbago','.ogggabbbbbbbbbbbagggo.','..ooogggggggggggggooo..','.....ooooooooooooo.....'], { o:'#140c14', a:'#5c5068', b:'#342c40', w:'#ffffff', g:'#f4bc2c' }],
  visor:[3, 1, 5, ['.oooooooooooooooo.','occwwcccccccccmmmo','ocwwccccccccccmmmo','occccccccccccmmmpo','.oooooooooooooooo.'], { o:'#14303c', c:'#30e0f8', w:'#f0ffff', m:'#f050d0', p:'#a02c94' }],
  cape:[2, 5, 13, ['.ggggggggggg....','oglllmmmmmddo...','oglllmmmmmmddo..','ollllmmmmmmddo..','ollllmmmmmmmddo.','olllmmlmmmmmddo.','olllmmlmmmdmmdo.','olllmmlmmmdmmddo','olllmmlmmmdmmddo','olllmmlmmmdmmddo','olllmmlmmmdmmddo','olllmmlmmmdmmddo','olllmmlmmmdmmddo','olllmmlmmmdmmddo','olllmmlmmmdmmddo','.ogggggggggggggo','..ooooooooooooo.'], { o:'#083c24', l:'#6cf0a4', m:'#28b468', d:'#168048', g:'#f4cc48' }, [8, 14]],
  hoodie:[2, 4, 13, ['..oooooooooo.','.olllmmmmmddo','ollooooooommd','.oloaaaaoomd.','..owmaamwmd..','...wmmmmwm...','...wmmmmwm...','.............','..dddddddd...','..dmmmmmmd...','..dmmmmmmd...'], { o:'#2c1454', l:'#b88cf4', m:'#8450d0', d:'#5c34a0', a:'#3c2070', w:'#ffffff' }],
  armor:[2, 4, 13, ['.oooo...oooo.','olllmo.ollmdo','ollmmmmmmmmdo','.ommmmmmmmdo.','.olmmwbmmmdo.','.olmmbbmmmdo.','.olmmmmmmmdo.','.oddddddddo..','.ollmmmmmdo..','.oddddddddo..','..ollmmmdo...'], GOLD],
  sword:[7, -10, 9, blade, { o:'#1c4c74', w:'#ffffff', c:'#a4f0ff', a:'#4cbce8', l:'#fff4a8', d:'#d89818', n:'#5c3408', g:'#8c5cc8', h:'#6038a0', p:'#ff5070' }],
  frostpick:[7, -9, 10, frost, { o:'#1c3c64', i:'#8cdcff', w:'#ffffff', e:'#3c94d8', r:'#e02c48', q:'#e8dce0' }],
};
// wings: the angel pair in gold, and a pair with skin between long fingers
const ANGEL = n => { const m = new RegExp(`"${n}", 2, (-?\\d+), -6, (\\d+), 36.*?"([^"]+)"`).exec(fs.readFileSync(OUT+'/src/rig_data.hpp', 'utf8')), w = +m[2]; return Array.from({ length:36 }, (_, y) => m[3].slice(y*w, y*w+w)); };
const GOLDW = { n:'#7c4808', i:'#fff4a8', o:'#f8c838', h:'#cc8814' }, DEVILW = { o:'#2c0410', b:'#5c1020', l:'#f86848', m:'#d02c38', d:'#981830' };
const bat = (() => { const J = [6,5], tips = [[17,8],[17,18],[13,26],[4,30]], root = [2,24], seg = (p, a, b) => { const dx = b[0]-a[0], dy = b[1]-a[1], t = Math.max(0, Math.min(1, ((p[0]-a[0])*dx+(p[1]-a[1])*dy)/(dx*dx+dy*dy))); return Math.hypot(p[0]-a[0]-dx*t, p[1]-a[1]-dy*t); }, poly = [root, J, ...tips];
  const inside = (x, y) => { let c = false; for (let i=0,j=poly.length-1;i<poly.length;j=i++) { const [a,b] = poly[i], [e,f] = poly[j]; if ((b > y) !== (f > y) && x < (e-a)*(y-b)/(f-b)+a) c = !c; } if (!c) return false; for (let i=0;i<3;i++) { const [a,b] = tips[i], [e,f] = tips[i+1], mx = (a+e)/2, my = (b+f)/2, dx = mx-J[0], dy = my-J[1], l = Math.hypot(dx, dy), r = Math.hypot(a-e, b-f)/2; if (Math.hypot(x-mx-dx/l*r*.45, y-my-dy/l*r*.45) < r*1.02) return false; } return true; };
  const at = (x, y) => { const p = [x, y]; if (seg(p, root, J) < 1.3 || Math.hypot(x-J[0]-1, y-J[1]+2.5) < 1.2) return 'b'; for (const t of tips) if (seg(p, J, t) < .62) return 'b'; return inside(x, y) ? 'f' : null; };
  return Array.from({ length:36 }, (_, y) => Array.from({ length:19 }, (_, x) => { const c = at(x, y); if (!c) return [[1,0],[-1,0],[0,1],[0,-1]].some(([a, b]) => at(x+a, y+b)) ? 'o' : '.'; if (c === 'b') return 'b'; const q = Math.hypot(x-J[0], y-J[1]); return q < 9 ? 'l' : q < 17 ? 'm' : 'd'; }).join('')); })();
Object.assign(PARTS, { goldwing_near:[2, 13, -6, ANGEL('wing_near'), GOLDW, [15, 18]], goldwing_far:[2, -9, -6, ANGEL('wing_far'), GOLDW, [7, 18], -1], devilwing_near:[2, 13, -6, bat, DEVILW, [15, 18]], devilwing_far:[2, -9, -6, bat.map(s => [...s].reverse().join('').slice(0, 18)), DEVILW, [7, 18], -1] });
const crop = i => { let a=i.w, b=i.h, c=0, e=0; for (let y=0;y<i.h;y++) for (let x=0;x<i.w;x++) if (i.d[(y*i.w+x)*4+3]) { a=Math.min(a,x); c=Math.max(c,x); b=Math.min(b,y); e=Math.max(e,y); } const w=c-a+1, h=e-b+1, d=new Uint8ClampedArray(w*h*4); for (let y=0;y<h;y++) d.set(i.d.subarray(((y+b)*i.w+a)*4, ((y+b)*i.w+a+w)*4), y*w*4); return { w, h, d }; };
for (const [id, n] of [[210,'frostpick'],[211,'pirate'],[212,'visor'],[213,'cape'],[218,'sword']]) NEW['gear_'+id] = crop(rows(PARTS[n][3], PARTS[n][4]));
for (const [id, n] of [[219,'goldwing'],[220,'devilwing']]) { const [a, b] = ['far','near'].map(k => crop(rows(PARTS[`${n}_${k}`][3], PARTS[`${n}_${k}`][4]))), w = a.w+b.w+2, h = Math.max(a.h, b.h), d = new Uint8ClampedArray(w*h*4); for (const [i, ox] of [[a, 0],[b, a.w+2]]) for (let y=0;y<i.h;y++) d.set(i.d.subarray(y*i.w*4, (y+1)*i.w*4), ((y+h-i.h)*w+ox)*4); NEW['gear_'+id] = { w, h, d }; }
const MORE = require('./more_gear.js');
{ const { parts, icons } = MORE.buildGearAssets({ img, rows, crop, icon, rep, BOOT, PANTS, trousers }); Object.assign(PARTS, parts); Object.assign(NEW, icons); }
const LUX = require('./luxury_gear.js');
const LUX_OUT = LUX.buildLuxuryAssets({ img, rows, crop, icon, rep, BOOT, PANTS, trousers });
Object.assign(PARTS, LUX_OUT.parts); Object.assign(NEW, LUX_OUT.icons); Object.assign(NEW, LUX_OUT.petSprites);
// ---------- pets, looking right; two steps each ----------
const PETS = {
  221:[{ o:'#4c2408', m:'#d8904c', l:'#f4c080', d:'#a86028', e:'#241008', w:'#ffffff', r:'#e03044', t:'#ff8098' }, ['...........oooo...','..........oddmmo..','oo.......oddmmmmo.','omo......odlwemmoo','.omo.....odllmmmee','..omooooooollllloo','..ommmmmmmrrrrro..','...ommmmmmmmmlo...','...ommmmmmmmllo...','...omdllllldmlo...'], ['...omoomo.omoomo..','...omo.omo.omoomo.','...oo...oo..oo.oo.'], ['....omomo..omomo..','....omomo..omomo..','....oo.oo..oo.oo..']],
  222:[{ o:'#2c2c3c', m:'#8c94ac', l:'#dce4f0', d:'#5c6480', e:'#50e070', r:'#3c84f0', p:'#ff94a8' }, ['oo.......oo...oo..','omo......omo.omo..','.omo.....ommmmmo..','.omo.....omeomeo..','.omo.....ommplmo..','..omoooooomllllo..','..ommdmmdmrrrrro..','...ommdmmdmmllo...','...ommmmmmmmllo...','...omllllllmmo....'], ['...omoomo.omomo...','...oo..oo..oo.oo..'], ['....omomo..omo....','....oo.oo..ooo....']],
  223:[{ o:'#0c3c24', m:'#38b858', l:'#b0f078', d:'#1c7c40', w:'#f8904c', v:'#c84c28', e:'#ffffff', k:'#101820', r:'#f4c428' }, ['..........y..y....','.........ommmmo...','.........omekmmoo.','.........omkkmmmmo','......oo.ommlllllo','o....owvoommllooo.','oo..owwvormmro....','.omoowwvommmo.....','..ommmmmmmmllo....','...omdmmmmlllo....','....oommmllmo.....'].map(s => s.replace(/y/g, 'r')), ['.....omo.omo......','.....oo..oo.......'], ['......oo..oo......']],
  224:[{ o:'#141c30', m:'#34486c', l:'#ffffff', d:'#22304c', e:'#141c30', b:'#ffa020', r:'#e03044' }, ['.....ooooo...','....ommmmmo..','...ommllmllo.','...ommlelelo.','...ommllbbbb.','...omrrrrro..','..ommmlllllo.','.omdmllllllo.','.odomllllllo.','..o.omlllllo.','....ommllllo.'], ['.....bbobbo..','....bbb.bbb..'], ['....bbo.obb..','...bbb..bbb..']],
  225:[{ o:'#4c1870', m:'#b060f0', l:'#e8c0ff', d:'#8038c0', w:'#ffffff', e:'#241030', r:'#50e8a8' }, ['................','.....oooooo.....','...oommmmmmoo...','..omllmmmmmmmo..','..omlmmwemweMo..'.replace('M','m'),'.ommmmmeemeemmo.','.ommmmmmmmmmmdo.','.orrrrrrrrrrrro.','.ommmmmdddmmmdo.'], ['.oddmmmmmmmmddo.','..oooooooooooo..'], ['.omdmmmmmmmmdmo.','oddddddddddddddo','.oooooooooooooo.']],
};
for (const [id, [pal, body, a, b]] of Object.entries(PETS)) { const legs = k => { const v = [...body, ...k]; return rows(v, pal); }; NEW[`pet_${id}_0`] = crop(legs(a)); NEW[`pet_${id}_1`] = crop(legs(b)); NEW['gear_'+id] = NEW[`pet_${id}_0`]; }

// ---------- platinum lock, golden love and the furnace ----------
{ const L = NEW.t_lock, d = new Uint8ClampedArray(L.d), ramp = [[0,'#1c2c44'],[70,'#3c5470'],[120,'#6c8cac'],[165,'#98bcd8'],[190,'#bcdcf0'],[215,'#e0f4ff'],[240,'#ffffff']].map(([v, c]) => [v, hex(c)]);
  for (let i=0;i<d.length;i+=4) if (d[i+3]) { const v = d[i]*.35+d[i+1]*.5+d[i+2]*.15; let c = ramp[0][1]; for (const [q, k] of ramp) if (v >= q) c = k; d.set(c, i); } NEW.t_platlock = { w:L.w, h:L.h, d };
  const gem = rows(['..w..','.wcw.','wcccw','.wbw.','..w..'], { w:'#ffffff', c:'#68e8ff', b:'#2c9cd8' }); for (let y=0;y<5;y++) for (let x=0;x<5;x++) if (gem.d[(y*5+x)*4+3]) d.set(gem.d.subarray((y*5+x)*4, (y*5+x)*4+4), ((y+15)*T+x+21)*4); }
NEW.t_world_clearer = img(T, T, (x, y) => { const u = x-15.5, v = y-15.5, d = Math.hypot(u, v), s = (a, b) => (x === a && Math.abs(y-b) < 3) || (y === b && Math.abs(x-a) < 3);
  if (s(27, 5) || s(5, 26)) return '#ffffff';
  if (d > 14.2) return null; if (d > 12.8) return '#0c2430';
  if (d > 10.6) return u+v < -4 ? '#fff4a8' : u+v > 6 ? '#c07814' : '#f8c428';
  if (d > 9.4) return '#143c58';
  const swirl = Math.sin(Math.atan2(v, u)*3 + d*.55);
  if (d < 2.8) return '#ffffff';
  if (Math.abs(u+v*.4) < 1.8 && d < 8.5) return '#fff8b0';
  return swirl > .25 ? '#98ffff' : swirl > -.35 ? '#38d8f8' : '#1888d0'; });
NEW.t_door_mover = img(T, T, (x, y) => { const m = 31, n = Math.min(x, y, m-x, m-y), c = Math.min(x, m-x)+Math.min(y, m-y);
  if (x < 2 || x > 29 || y < 2 || y > 29 || c < 6) return null;
  if (n === 2 || c === 6) return '#142438';
  if (n === 3 || c === 7) return x < 16 || y < 16 ? '#ffffff' : '#9cb8d4';
  if (x >= 7 && x <= 15 && y >= 9 && y <= 24) { if (x === 7 || x === 15 || y === 9 || y === 24) return '#4c2c10'; if (y > 10 && y < 15 && x > 8 && x < 14) return '#8cdcff'; if (x === 13 && y === 18) return '#ffd850'; return (x+y)%4 === 0 ? '#a86c38' : '#c88c50'; }
  const ay = Math.abs(y-16);
  if (x >= 17 && x <= 26 && (ay <= 1 || (x >= 22 && ay <= 26-x))) return ay === 0 && x < 25 ? '#fff8b0' : '#f8b420';
  if ((x === 18 && ay === 2) || (x === 22 && ay === 5)) return '#7c4008';
  return x < 16 && y < 16 ? '#f4faff' : '#dcecf8'; });
const heart = (x, y, r) => { const u = Math.abs(x)/r, v = -y/r; return u*u+(v-Math.sqrt(u)*.72)**2*1.25 < 1; };
NEW.t_love = tile('#7c4404', (x, y) => { const n = near(x, y), u = x-15.5, v = y-16; if (n === 1) return y === 1 || x === 1 ? '#fff8c0' : '#c07c10'; if (n === 2) return y === 2 || x === 2 ? '#ffe068' : '#e09c18';
  if (heart(u, v, 9.6)) { if (!heart(u, v, 8)) return '#8c1440'; return Math.hypot(u+4, v+4.4) < 1.9 ? '#ffffff' : u+v < -3 ? '#ff8cb4' : u+v < 6 ? '#f84c80' : '#d02860'; } if (heart(u, v, 11)) return '#fff0a0';
  return (x+y)%7 === 0 ? '#ffe880' : x+y < 28 ? '#ffd040' : '#f4b424'; });
NEW.t_love_crystal = img(T, T, (x, y) => { const u = x-15.5, v = y-16; const star = (a, b) => (x === a && Math.abs(y-b) < 3) || (y === b && Math.abs(x-a) < 3); if (star(27, 4) || star(4, 25)) return '#ffffff'; if (!heart(u, v, 13.4)) return null; if (!heart(u, v, 12)) return '#7c4404';
  const f = v < -3 ? (u < 0 ? (u+v < -9 ? '#fffbd8' : '#ffe878') : u > 7 ? '#f0b020' : '#ffd848') : u < 0 ? (u*1.1+v > 4 ? '#e89c14' : '#ffc830') : (u*-1.1+v > 1 ? '#c8780c' : '#d88c10'); return Math.abs(v+3) < .6 || Math.abs(u) < .6 && v > -8 ? '#fff4a8' : heart(u, v, 10.8) ? f : '#ffb820'; });
const oven = lit => tile('#20262e', (x, y) => { const n = near(x, y), u = Math.abs(x-15.5), mouth = u < 9.5 && y > 13 && y < 27 && !(y < 16 && u > 9.5-(16-y));
  if (mouth) { if (lit) return u > 8.4 || y < 15 || y > 25 ? '#ffb030' : (y-14)%4 === 3 ? '#5c2408' : (x+y)%5 < 2 ? '#fff080' : '#ff9420'; if (y > 21) { const h = Math.sin(x*1.7)*2+24; return y > h ? (x*3+y)%5 < 2 ? '#ffe060' : '#ff8018' : '#601c10'; } return y > 18 ? '#3c1410' : '#1c1014'; }
  if (u < 11 && y > 11 && y < 29) return y < 13 || u > 10 ? '#d8a83c' : '#a87418'; if (y > 3 && y < 9 && u < 9) return x%3 === 0 ? '#3c444f' : lit ? '#ff9c30' : '#5c646f'; if (n === 1) return y === 1 || x === 1 ? '#c0c8d0' : '#4c545f'; const b = (y>>2)%2*4; return y%4 === 0 || (x+b)%8 === 0 ? '#5c646f' : (x*7+y*3)%11 < 2 ? '#98a0ac' : '#808893'; });
NEW.t_furnace = oven(false); NEW.t_furnace_on = oven(true);

// ---------- a hundred more blocks ----------
{ const B = require('./blocks.js'), n = h => '0x'+h.slice(1); for (const b of B.BLOCKS) { NEW['t_'+b.img] = img(T, T, b.draw); NEW['seed_'+b.id] = A.seed(b.c);
    if (!b.v) { for (let s=0;s<4;s++) NEW[`tree_f${b.f}_${s}`] = half(A.tree(s, b.c, 0)); for (let q=2;q<6;q++) NEW[`ripe_f${b.f}_${q}`] = half(A.tree(4, b.c, q)); } }
  fs.writeFileSync(OUT+'/src/blocks_data.hpp', `// Generated by src/items_cpp.js from src/blocks.js. Do not edit by hand.
// id, name, picture, hits, seconds to grow, gems, colours, info, goes behind
inline const Item BLOCKS[] = {
${B.BLOCKS.map(b => `  {${b.id},"${b.name}","${b.img}",${b.hp},${b.grow},${b.gem},{${b.c.map(n).join(',')}},"",${b.bg}},`).join('\n')}
};
inline const char* const FAMILIES[] = {${B.FAMILIES.map(f => `"${f}"`).join(',')}};
inline const int BLOCK_MIXES[][3] = {${B.RECIPES.map(r => `{${r}}`).join(',')}};
`); }

// ---------- water, fish, the rod and what lives in caves ----------
for (let f=0;f<4;f++) for (const top of [0,1]) NEW[`water_${top}_${f}`] = img(T, T, (x, y) => { const w = Math.round(Math.sin((x+f*8)/T*Math.PI*2)*1.4)+3; if (top && y < w) return null; if (top && y < w+2) return '#e8fbffe0'; if (top && y < w+4) return '#8cdcffc0'; const n = y%16, u = ((x+(y>>4)*13+f*8)%32+32)%32, c = Math.round(Math.sin(u/32*Math.PI*2)*1.5)+7; return n === c && u%16 < 9 ? '#5cb4f8b0' : n === c+7 && u%16 > 9 ? '#3488dca8' : '#3c90e8a0'; });
NEW.t_water = img(T, T, (x, y) => { const u = Math.abs(x-15.5), w = 13-(y-9)*.16; if (y < 10) { const d = D2(x-15.5, (y-10)*1.4); return d > 11 && d < 13.4 ? d < 12 ? '#e4ecf4' : '#5c6878' : null; } if (y > 30 || u > w) return null; if (u > w-1 || y === 30) return '#2c3440'; if (y < 14) return y === 10 ? '#dcf8ff' : u < 9 && y < 13 ? '#8cdcff' : '#3c90e8'; return y === 20 || y === 27 ? '#6c7888' : x < 10 ? '#e4ecf4' : x > 21 ? '#8c98a8' : '#bcc8d4'; });
const FISH = { sardine:['#88b0d0','#e8f4ff','#3c5878'], carp:['#c08c3c','#ffe0a0','#5c3c10'], trout:['#68a878','#f8c8b8','#244c38'], puffer:['#f4d040','#fffbe0','#8c6410'], koi:['#ffb020','#fff4c0','#a04808'] };
Object.entries(FISH).forEach(([n, [m, l, o]], i) => { const round = n === 'puffer'; NEW['t_fish_'+n] = img(T, T, (x, y) => { const at = (x, y) => { const u = (x-18)/(round ? 10 : 11.5), v = (y-16)/(round ? 9.5 : 6.4); if (u*u+v*v < 1) return 1; if (x > 2 && x < 9 && Math.abs(y-16) < (9-x)*.9+1.4 && !(x < 4 && Math.abs(y-16) < 2)) return 2; if (y > 6 && y < 11 && x > 13 && x < 22 && y > 6+Math.abs(x-16)*.6) return 2; if (round && (x+y)%5 === 0 && Math.hypot(x-18, y-16) < 12) return 2; return 0; }, k = at(x, y);
  if (!k) return [[1,0],[-1,0],[0,1],[0,-1]].some(([a, b]) => at(x+a, y+b)) ? '#1c2030' : null; if (Math.hypot(x-25, y-14) < 1.8) return x < 25.5 && y < 14 ? '#ffffff' : '#101420'; if (k === 2) return (x+y)%3 ? m : o; if (x === 22 && y > 12 && y < 20) return o; if (y > 18) return l; if (n === 'trout' && (x*5+y*3)%11 < 2) return '#e84860'; if (n === 'koi' && Math.sin(x*.7+y*.4) > .5) return '#f04828'; if (n === 'sardine' && y === 13) return o; return y < 13 && (x+y*2)%6 === 0 ? l : m; }); });
NEW.t_fish_boot = crop(rows(['....ooooooo.....','...oddddddo.....','...ommmmmmo.....','...ommlmmmo.....','...ommlmmmo.....','...ommmmmmo.....','...ommlmmmo.....','...ommmmmmoooo..','...ommmmmmmmmmo.','...ommmmmmmmmmmo','...oddddddddddmo','..osssssssssssso','...oooooooooooo.'], { o:'#2c1c10', d:'#6c4830', m:'#8c6444', l:'#d8c08c', s:'#4c3424' }));
const ROD = Array.from({ length:26 }, (_, y) => Array.from({ length:26 }, (_, x) => x-y === 0 ? (x > 20 ? 'g' : x > 17 || x === 9 || x === 3 ? 'h' : 'm') : x-y === 1 ? (x > 20 ? 'g' : 'd') : x-y > 1 && x-y < 4 && x > 18 && x < 22 ? 'r' : '.').join(''));
PARTS.rod = [7, -19, 3, ROD, { m:'#c88c48', d:'#7c4c20', g:'#3c3c4c', h:'#f0c040', r:'#d8e0e8' }];
NEW.gear_226 = img(18, 18, (x, y) => { const c = ROD[y+8]?.[x+8]; if (c && c !== '.') return PARTS.rod[4][c]; return x === 0 && y > 0 && y < 13 ? '#e8f4ff' : x < 3 && y > 11 && y < 16 ? y < 14 ? '#f04050' : '#ffffff' : null; });
const ZOMBIE = { o:'#14241c', g:'#7cb060', l:'#a8d484', d:'#50803c', w:'#fff8d0', r:'#e02828', b:'#4c6c9c', c:'#34507c', p:'#5c4a3c', q:'#40322a', t:'#f0f0e0', h:'#34402c' };
const ZTOP = ['....ooooooooo.....','...ohhhhhhhhho....','..ohhghhhghhhho...','..oggggggggggdo...','..oglllggllgggdo..','..oglwwwggwwwgdo..','..oggwrwggwrwgdo..','..ogggggggggggdo..','..oggooooooogddo..','..ogoototoogdddo..','...oddddddddddo...','....oooooooooo....','...obbbbbcbbbco...','ooooobbbbbbbbco...','gllggobbbbbbbbco..','oggggobbcbbbbbco..','oooooobbbbbbbcco..','....obbbbbgbbbco..','....obcbbggbbcco..','....occcccccccco..','....oppppppppqo...','....oppppppppqo...'];
NEW.mob_0_0 = rows([...ZTOP,'....opppqopppqo...','....opppqoopppqo..','...opppqo.opppqo..','...opppqo..opppo..','..oogggo...oggdoo.','..ogggdo...ogggdo.','..oooooo...oooooo.'], ZOMBIE);
NEW.mob_0_1 = rows([...ZTOP,'.....opppopppqo...','.....opppppppqo...','.....opppqpppqo...','.....opppqpppo....','.....ogggogggo....','....ogggdogggdo...','....ooooooooooo...'], ZOMBIE);
const BAT = { o:'#1c1028', m:'#6c4888', l:'#a078c0', d:'#443060', e:'#ff5040', w:'#ffffff', p:'#f0a0b0' };
NEW.mob_1_0 = rows(['.........o..o.........','.oo.....opoopo.....oo.','oddoo...ommmmo...ooddo','odddmoo.ommmmo.oomdddo','odmdmmmoomeemoommmdmdo','oddmddmmmmwwmmmmddmddo','.odo.oddmllllmddo.odo.','..o...oo.ollo.oo...o..','..........oo..........'], BAT);
NEW.mob_1_1 = rows(['.........o..o.........','........opoopo........','........ommmmo........','........ommmmo........','.......oomeemoo.......','.....oommmwwmmmoo.....','...oomdmmllllmmdmoo...','..omddmddolloddmddmo..','..oddo.oo.oo.oo.oddo..','.oddo............oddo.','.ooo..............ooo.'], BAT);
NEW.bobber = rows(['..o..','.oro.','orrro','owwwo','.ooo.'], { o:'#1c2030', r:'#f03848', w:'#ffffff' });
NEW.ui_air = rows(['..ooooo..','.obbbbbo.','obwwbbbbo','obwbbbbbo','obbbbbbbo','obbbbbbbo','obbbbbcbo','.obbbcbo.','..ooooo..'], { o:'#14406c', b:'#68c8ff', w:'#ffffff', c:'#c8f4ff' });
NEW.ui_heart = rows(['.ooo.ooo.','orrrorrro','orwrrrrro','orrrrrrdo','.orrrrdo.','..orrdo..','...odo...','....o....'], { o:'#3c0410', r:'#f83c54', w:'#ffffff', d:'#b01c34' });

// ---------- the interface ----------
const cell = (r, i) => img(20, 20, (x, y) => { const m = 19, n = Math.min(x, y, m-x, m-y), c = Math.min(x, m-x)+Math.min(y, m-y); if (c < 2) return null; return n === 0 || c === 2 ? '#0c2430' : n === 1 || c === 3 ? r : i; });
for (const [n, r, i] of [['blue','#78c0dc'],['purple','#a868d8'],['orange','#f08038'],['green','#78c878'],['tan','#d8c088'],['grey','#707c84','#24303890']]) NEW['cell_'+n] = cell(r, i || '#0c2c3cd8');
NEW.ui_sel = img(24, 24, (x, y) => { const m = 23, n = Math.min(x, y, m-x, m-y), a = Math.min(x, m-x), b = Math.min(y, m-y); if (Math.max(a, b) > 8 || n > 2 || a+b < 1) return null; return n === 2 ? '#a86008' : n === 0 ? '#ffe068' : '#ffb01c'; });
NEW.ui_check = rows(['........www','.......wccw','......wcccw','ww...wcccw.','wcw.wcccw..','wccwcccw...','.wcccccw...','..wcccw....','...www.....'], { w:'#ffffff', c:'#f06820' });
NEW.ui_handle = img(30, 9, (x, y) => { const n = Math.min(x, y, 29-x), c = Math.min(x, 29-x)+y; return c < 2 ? null : n === 0 || c === 2 ? '#0c2430' : n === 1 || c === 3 ? '#c8ecfc' : (y === 4 || y === 6) && x > 6 && x < 23 ? '#c8ecfc' : '#5ca8cc'; });
NEW.ui_list = img(20, 20, (x, y) => { const n = Math.min(x, y, 19-x, 19-y), c = Math.min(x, 19-x)+Math.min(y, 19-y); if (c < 2) return null; if (n === 0 || c === 2) return '#0c2430'; if (n === 1 || c === 3) return '#8cd0ec'; if (n === 2) return '#f4fcff'; const r = (y-4)%4; return y > 3 && y < 16 && r < 2 && x > 3 && x < 16 && x !== 6 ? (x < 6 ? '#3c98c4' : '#5cb4dc') : '#f4fcff'; });
NEW.ui_bubble = img(20, 20, (x, y) => { const on = (x, y) => ((x-9.5)/9)**2+((y-7.5)/6.8)**2 < 1 || y > 11 && y < 18 && x > 11 && x < 17 && x-y < 0 && x+y > 25 && x > 10+(y-11)*.7; return on(x, y) ? on(x, y+1) && on(x+1, y) ? '#ffffff' : '#c4dce8' : on(x+1,y)||on(x-1,y)||on(x,y+1)||on(x,y-1) ? '#0c2430' : null; });
// moderators fly this instead of a country: a gold-rimmed blue flag with a white shield and star
NEW.flag_mod = rows(['ooooooooooooooooo','ohhhhhhhhhhhhhhho','ohbbwwwwwwwwwbbgo','ohbbwccccccdwbbgo','ohbbwcccycddwbbgo','ohbbwcyyyyydwbbgo','ohddwccyyyddwddgo','ohdddwcycyddwddgo'.slice(0,17),'ohdddwcccddwdddgo','ohddddwccdwddddgo','ogggggggwgggggggo','ooooooooooooooooo'], { o:'#101c38', h:'#ffe880', g:'#d89818', b:'#3c8cff', d:'#1c50c0', c:'#48b4ff', w:'#ffffff', y:'#ffe040' });
const arrow = f => img(14, 14, (x, y) => { const on = (x, y) => f(x, y); return on(x, y) ? '#ffffff' : on(x+1,y)||on(x-1,y)||on(x,y+1)||on(x,y-1) ? '#0c2430' : null; }), tri = (a, b) => b >= 1 && b < 7 && Math.abs(a-6.5) < b || b >= 7 && b < 12 && Math.abs(a-6.5) < 2.6;
NEW.ui_aUp = arrow((x, y) => tri(x, y)); NEW.ui_aLeft = arrow((x, y) => tri(y, x)); NEW.ui_aRight = arrow((x, y) => tri(y, 13-x));
let o = '// Generated by src/items_cpp.js. Do not edit by hand.\n#pragma once\n#include "rig_data.hpp"\nnamespace rigdata {\nstruct Extra { Part part; unsigned char pal[17][3]; };\ninline const Extra EXTRAS[] = {\n';
for (const [n, [bone, x, y, r, pal, piv, dir]] of Object.entries(PARTS)) { const w = Math.max(...r.map(s => s.length)), k = Object.keys(pal); o += `  {{"${n}", ${bone}, ${x}, ${y}, ${w}, ${r.length}, ${!!piv}, ${piv?.[0]||0}, ${piv?.[1]||0}, ${dir||1}, "${r.map(s => [...s.padEnd(w, '.')].map(c => c === '.' ? '.' : String.fromCharCode(97+k.indexOf(c))).join('')).join('')}"}, {${k.map(c => `{${hex(pal[c]).slice(0, 3)}}`).join(',')}}},\n`; }
const ALL_DYES = [...MORE.DYE_ROWS, ...LUX_OUT.extraDyes];
o += '};\n// dark to light, for recolouring sleeves, trousers and shoes\ninline const unsigned char DYE[' + ALL_DYES.length + '][5][3] = {\n' + ALL_DYES.map(r => `  {${r.map(c => `{${hex(c).slice(0, 3)}}`).join(',')}},\n`).join('') + '};\n}\n';
fs.writeFileSync(OUT+'/src/gear_data.hpp', o);

// Generate cpp/src/luxury_data.hpp (items, shop offers, wear metadata)
{
  const esc = s => String(s).replace(/\\/g, '\\\\').replace(/"/g, '\\"');
  const itemRows = LUX_OUT.defs.map(d =>
    `  {${d.id},"${esc(d.name)}",0,0,0,0,{},"${esc(d.info)}",false,false,"${d.slot}",${d.rare}},`
  ).join('\n');
  const shopRows = LUX_OUT.defs.map(d =>
    `  {"lx_${d.id}","${d.cat}",${d.price},${d.id},1},`
  ).join('\n');
  const wearRows = LUX_OUT.defs.map(d => {
    const sc = { hand:0, hair:1, head:2, face:3, back:4, shirt:5, pants:6, feet:7, pet:8 }[d.slot];
    const pA = d.wingStem ? `"${d.wingStem}_far"` : d.partName ? `"${d.partName}"` : 'nullptr';
    const pB = d.wingStem ? `"${d.wingStem}_near"` : 'nullptr';
    const tint = d.tint || d.pantsTint || d.feetTint || 0;
    const pwr = d.power || 1;
    const wing = d.wingStem ? 'true' : 'false';
    const fly = (d.pet && (d.pet.fly || /Dragon|Phoenix|Drone|Griffin|Owl|Crystal|Bot|Koi/i.test(d.name))) ? 'true' : 'false';
    const rainbow = (d.pet && d.pet.rainbow) ? 'true' : 'false';
    const ht = d.slot === 'head' ? (d.part[2] <= -8 ? 59 : d.part[2] <= -5 ? 56 : 53) : d.slot === 'hair' ? (d.part[2] <= -4 ? 54 : 50) : 47;
    return `  {${d.id},${sc},${pA},${pB},${tint},${pwr},${wing},${fly},${rainbow},${ht}},`;
  }).join('\n');
  fs.writeFileSync(OUT+'/src/luxury_data.hpp', `// Generated by src/items_cpp.js from src/luxury_gear.js. Do not edit by hand.\n#pragma once\n\n// Luxury Item definitions (IDs 278..299 and 601..807)\n#define LUXURY_ITEMS_LIST \\\n${itemRows.replace(/\n/g, ' \\\n')}\n\n#define LUXURY_SHOP_LIST \\\n${shopRows.replace(/\n/g, ' \\\n')}\n\nstruct LuxuryWear { int id, slot; const char *partA, *partB; int tint, power; bool wing, flyPet, rainbowPet; int headTop; };\ninline const LuxuryWear LUXURY_WEAR[] = {\n${wearRows}\n};\n`);
}

// ---------- panels and buttons: see-through teal with a pale rim ----------
const skin = (o, r, a, b, s) => img(12, 12, (x, y) => { const m = 11, k = Math.min(x, y, m-x, m-y), c = Math.min(x, m-x)+Math.min(y, m-y); if (c < 2) return null; if (k === 0 || c === 2) return o; if (k === 1 || c === 3) return r; if (k === 2) return y === 2 || x === 2 ? s : y < 6 ? a : b; return y < 6 ? a : b; });
const btn = ['#7cb8d4','#70acc8'];
Object.assign(NEW, { skin_panel:skin('#0c2430','#a8e0f4','#28708ce0','#28708ce0','#28708ce0'), skin_field:skin('#0c2430','#78c0dc','#103c50e0','#103c50e0','#103c50e0'), skin_blue:skin('#143848','#a4d8ec',...btn,'#90c8e0'), skin_green:skin('#0c3010','#dcffc8','#5cc040','#54b43c','#84e064'), skin_gold:skin('#3c2408','#ffe868','#ccb040','#c8ac3c','#a48c2c'), skin_red:skin('#3c0408','#ff6060','#c42430','#b81c28','#d83c44'), skin_crimson:skin('#2c0408','#ff3c3c','#6c2040','#6c2040','#501834'), skin_grey:skin('#1c3440','#90a8b4','#7c98a4','#7490a0','#88a0ac'), skin_steel:skin('#0c2430','#a8e0f4','#28708cf0','#28708cf0','#28708cf0'), skin_card:skin('#0c2430','#c0ecfc','#5ca4c4','#589ebe','#4c90b0') });

// ---------- repack the atlas ----------
const raw = fs.readFileSync(OUT+'/assets/atlas.bmp'), off = raw.readUInt32LE(10), aw = raw.readInt32LE(18), ah = raw.readInt32LE(22), list = [];
for (const l of fs.readFileSync(OUT+'/assets/atlas.txt', 'utf8').trim().split('\n')) { const [n, ...b] = l.split(' '), [x, y, w, h] = b.map(Number); if (n.startsWith('drop_')) continue; const d = new Uint8ClampedArray(w*h*4); for (let j=0;j<h;j++) for (let i=0;i<w;i++) { const p = off+((ah-1-y-j)*aw+x+i)*4; d.set([raw[p+2], raw[p+1], raw[p], raw[p+3]], (j*w+i)*4); } list.push({ n, w, h, d }); }
const get = n => list.find(s => s.n === n);
// fist and wrench without their old frame, and a red gem for the counter
for (const [n, src] of [['ui_iFist','ui_cellFist_0'],['ui_iWrench','ui_cellWrench_0']]) { const s = get(src), col = i => '#'+[0,1,2].map(c => s.d[i*4+c].toString(16).padStart(2, '0')).join(''); NEW[n] = img(16, 16, (x, y) => { const i = (y+3)*s.w+x+3; return s.d[i*4+2] >= s.d[i*4] && s.d[i*4] < 70 ? null : col(i); }); }
NEW.ui_gem = rows(['....ooooooo.....','..ooaaaabbboo...','.oaawaaabbbbco..','oaawwaaaabbbcco.','oaaaaaaaabbbccco','ommmmmmmmmnnnnno','.ommmmmmmmnnndo.','..ommmmmmnnndo..','...ommmmmnndo...','....ommmnndo....','.....ommndo.....','......omdo......','.......oo.......'], { o:'#50000c', w:'#ffffff', a:'#ff8088', b:'#ff4c58', c:'#d82838', m:'#f02c3c', n:'#c01828', d:'#900c1c' });
for (let i=list.length;i--;) if (NEW[list[i].n]) list.splice(i, 1);
for (const n in NEW) list.push({ n, ...NEW[n] });
// things lying on the ground: at most 16 pixels, with a white border and a dark line around it
const small = s => { const z = Math.min(1, 16/Math.max(s.w, s.h)), w = Math.max(1, Math.round(s.w*z)), h = Math.max(1, Math.round(s.h*z)); return img(w, h, (x, y) => { const q = [0,0,0]; let n = 0, all = 0; for (let j=Math.floor(y*s.h/h);j<Math.ceil((y+1)*s.h/h);j++) for (let i=Math.floor(x*s.w/w);i<Math.ceil((x+1)*s.w/w);i++) { const k = (j*s.w+i)*4; all++; if (s.d[k+3] > 127) { n++; for (let c=0;c<3;c++) q[c] += s.d[k+c]; } } return n*2 >= all && n ? '#'+q.map(c => Math.round(c/n).toString(16).padStart(2, '0')).join('') : null; }); };
const border = s => img(s.w+4, s.h+4, (X, Y) => { const on = (x, y) => x >= 0 && y >= 0 && x < s.w && y < s.h && s.d[(y*s.w+x)*4+3] > 0, x = X-2, y = Y-2; if (on(x, y)) return '#'+[0,1,2].map(c => s.d[(y*s.w+x)*4+c].toString(16).padStart(2, '0')).join(''); let d = 9; for (let j=-2;j<3;j++) for (let i=-2;i<3;i++) if (on(x+i, y+j)) d = Math.min(d, Math.max(Math.abs(i), Math.abs(j))+(i && j ? .5 : 0)); return d <= 1.5 ? '#ffffff' : d <= 2 ? '#1c3040' : null; });
for (const s of [...list]) if (/^(seed_\d+|gear_\d+|gem_\d+)$/.test(s.n) || /^t_/.test(s.n) && !/crack/.test(s.n)) list.push({ n:'drop_'+s.n, ...border(small(s)) });
const W = 2048; let x = 0, y = 0, row = 0; list.sort((a, b) => b.h-a.h || b.w-a.w || (a.n < b.n ? -1 : 1)); for (const s of list) { if (x+s.w > W) { x = 0; y += row+1; row = 0; } s.x = x; s.y = y; x += s.w+1; row = Math.max(row, s.h); }
const H = y+row, head = Buffer.from(raw.subarray(0, off)), px = Buffer.alloc(W*H*4); for (const s of list) for (let j=0;j<s.h;j++) for (let i=0;i<s.w;i++) { const f = (j*s.w+i)*4, t = ((H-1-s.y-j)*W+s.x+i)*4; px[t] = s.d[f+2]; px[t+1] = s.d[f+1]; px[t+2] = s.d[f]; px[t+3] = s.d[f+3]; }
head.writeUInt32LE(off+px.length, 2); head.writeInt32LE(W, 18); head.writeInt32LE(H, 22); head.writeUInt32LE(px.length, 34);
fs.writeFileSync(OUT+'/assets/atlas.bmp', Buffer.concat([head, px])); fs.writeFileSync(OUT+'/assets/atlas.txt', list.map(s => [s.n, s.x, s.y, s.w, s.h].join(' ')).join('\n')+'\n');
console.log(list.length, 'resim,', Object.keys(NEW).length, 'yenilendi,', W+'x'+H);
