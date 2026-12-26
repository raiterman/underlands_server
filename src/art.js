// Tiles, forest backdrop and pixel HUD. Works in Node and the browser (global ART).
(function (root) {
const T = 32;
const hex = h => [1,3,5].map(i => parseInt(h.substr(i,2),16));
const rnd = (x, y, s=0) => { let h = Math.imul(x*374761393 + y*668265263 + s*1274126177 | 0, 1103515245); h = Math.imul(h ^ h>>>13, 1274126177); return ((h ^ h>>>16)>>>0)/4294967296; };
function image(w, h, f) { const d = new Uint8ClampedArray(w*h*4); for (let y=0;y<h;y++) for (let x=0;x<w;x++) { const c = f(x,y); if (c) { const v = typeof c==='string'?hex(c):c; d.set([v[0],v[1],v[2],v[3]??255], (y*w+x)*4); } } return { w, h, d }; }

// ---------- blocks ----------
// Full 32x32 art, the same pixel size as the character. Bright colours, texture built
// from shapes, thin outlines in the block's own hue and no inner shading. Soft materials
// join up with their neighbours. Edge bits: 1 up, 2 right, 4 down, 8 left, 16 UL, 32 UR, 64 DR, 128 DL.
const full = f => image(T, T, f), chunky = f => image(T, T, (x, y) => f(x>>1, y>>1));
const wrap = d => ((d+16)&31)-16;
// pebbles [x, y, rx, ry] that repeat across tiles: 1 lit edge, 2 body, 3 lower edge
const pebble = (x, y, list) => { for (const [a,b,p,q] of list) { const u = wrap(x-a), v = wrap(y-b), r = u*u/(p*p)+v*v/(q*q); if (r > 1) continue; const lo = u*u/(p*p)+(v+1)*(v+1)/(q*q) > 1, hi = (u-1)*(u-1)/(p*p)+(v-1)*(v-1)/(q*q) > 1; return lo ? 3 : hi ? 1 : 2; } return 0; };
// cracked-stone cells: which stone, and how far from the joint
const cells = (x, y, pts) => { let a = 1e9, b = 1e9, n = 0, U = 0, V = 0; pts.forEach(([p,q], i) => { const u = wrap(x-p), v = wrap(y-q), d = Math.hypot(u, v*1.15); if (d < a) { b = a; a = d; n = i; U = u; V = v; } else if (d < b) b = d; }); return { n, gap:b-a, u:U, v:V }; };
const PEB = [[[5,9,3.6,2.8],[21,5,2.6,2.2],[14,17,4.4,3.2],[27,20,3.4,3],[6,26,2.8,2.4],[19,28,3.8,2.6]],[[9,6,4.2,3],[25,11,3.4,2.8],[4,18,2.6,2.2],[16,22,3.6,3],[28,27,3.8,2.8],[8,29,2.6,2]],[[15,7,3.2,2.6],[28,4,2.6,2],[6,14,4,3],[22,17,4.2,3],[12,25,3,2.4],[27,28,3.2,2.4]]];
const GRIT = [[[12,3],[29,13],[10,21],[24,25],[1,31]],[[18,2],[15,13],[24,19],[10,16],[21,29]],[[6,4],[14,14],[1,21],[19,26],[31,20]]];
const CELL = [[4,5],[15,3],[26,7],[9,14],[20,14],[30,18],[3,23],[14,24],[24,26]];
// overlapping leaves, front to back: centre, tilt, shade
const LEAFC = [['#c0f868','#80dc3c','#a4ec54'],['#a0ec50','#60c832','#84dc44'],['#88dc44','#4cb42c','#6cc83a']];
const LEAF = Array.from({ length:28 }, (_, i) => [(i%4)*8+(i>>2&1)*4+Math.floor(rnd(i, 1, 77)*4), 30-(i>>2)*4.5+Math.floor(rnd(i, 2, 77)*3), rnd(i, 3, 77) > .5 ? 1 : -1, Math.floor(rnd(i, 4, 77)*3)]);
const soil = (base, pal, dots) => (x, y, v) => { const k = pebble(x, y, PEB[v]); if (k) return pal[k-1]; for (const [a,b] of GRIT[v]) { const u = wrap(x-a), w = wrap(y-b); if (u>=0&&u<2&&w>=0&&w<2) return u+w ? dots[0] : dots[1]; } const r = rnd(x>>1, y, 5+v); return r > .9 ? dots[2] : r < .08 ? dots[3] : base; };
const heart = (x, y, a, b, c, m) => { const u = x-a, v = y-b; return u===0&&v===0 ? m : Math.abs(u)+Math.abs(v) === 1 ? c : null; };
const MAT = {
  dirt: { e:['#7a4318','#d8984e'], f:soil('#b87434', ['#ecbc78','#d69850','#96561f'], ['#96561f','#dca660','#ae6a2c','#c27e3c']) },
  sand: { e:['#b98a3c','#fff4c4'], f(x, y, v) { const k = pebble(x, y, [[7+v*9&31,24-v*5,2.4,1.8],[25-v*6&31,8+v*4,1.8,1.6]]); if (k) return ['#ffffff','#f6e4c4','#d0a45c'][k-1]; const w = (y*1 + Math.round(Math.sin((x+v*7)*Math.PI/16)*2) + 64) % 8, d = (x+v*5+(y>>3)*11) % 32; return w === 0 && d < 23 ? '#dcb464' : w === 1 && d < 21 ? '#fff0b8' : rnd(x, y, 41+v) > .95 ? '#e0ba6c' : '#f2d488'; } },
  snow: { e:['#8cacd8','#ffffff'], f(x, y, v) { for (const [a,b] of [[6+v*8,9],[23-v*5,18+v*3],[11+v*4,27]]) { const u = Math.abs(wrap(x-a)), w = Math.abs(wrap(y-b)); if (u+w === 0) return '#ffffff'; if ((u === 0 || w === 0) && u+w < 3 || u === 1 && w === 1) return '#a8ccf4'; } const k = pebble(x, y, PEB[v]); return k === 3 ? '#cfe0f6' : k ? '#ffffff' : '#f0f6ff'; } },
  ice: { e:['#4a9cd0','#ffffff'], f(x, y, v) { const s = (x+y) & 31, c = cells(x, y, CELL); if (v !== 1 && (s < 3 || s === 5) && (x+v*4&31) > 6) return '#f4feff'; if (c.gap < .8) return '#d8f6ff'; if (c.gap < 2 && c.u+c.v < 0) return '#c4f0ff'; return ['#9adcf8','#a6e2fb','#90d6f5'][c.n%3]; } },
  leaves: { e:['#1d6c1c','#b4f060'], f(x, y, v) {
    for (const [a,b,r] of [[],[[9,12,2.4],[20,23,2.4]],[[22,9,2.4]]][v]) { const d = Math.hypot(x-a, y-b); if (d < r) return x < a && y < b ? '#ffd8dc' : '#f4485c'; if (d < r+1) return '#a81c38'; }
    for (const [a,b,t,c] of LEAF) { const u = wrap(x-a), w = wrap(y-b), p = (u+w*t)*.7071, q = (w-u*t)*.7071, h = 3.1*(1-(p*p)/42); if (Math.abs(p) > 6.2 || Math.abs(q) > h) continue; if (w > 0 && Math.abs(q) > h-1) return '#2c8a22'; if (Math.abs(q) < .5 && Math.abs(p) < 4) return LEAFC[c][2]; return w < 0 && Math.abs(q) > h-1.3 ? LEAFC[c][0] : LEAFC[c][1]; }
    return '#2f9226'; } },
  lava: { e:['#d8400c','#fff4a0'], f(x, y, v) { for (const [a,b,r] of [[[9,11,2.6]],[[22,20,3.2],[8,25,1.8]],[[14,22,2.4]]][v]) { const d = Math.hypot(x-a, y-b); if (d < r) return x < a && y < b ? '#ffffff' : '#fff080'; if (d < r+1.2) return '#ffa828'; } const c = cells(x + Math.round(Math.sin(y*Math.PI/8)), y, CELL), g = c.gap; return g < 1.6 ? '#fff28c' : g < 3.2 ? '#ffd040' : g < 5.4 ? '#ffa024' : c.n%2 ? '#f8761a' : '#fb8420'; } },
  bedrock: { e:['#33304a','#a8a4c0'], f(x, y, v) { const c = cells(x, y, CELL); if (c.gap < 1.3) return '#3c3854'; if (c.gap < 2.6 && c.u+c.v < 0) return '#9a96b4'; return ['#686480','#747090','#5e5a78'][c.n%3]; } },
  cave: { e:['#4a2c1c','#80583c'], f:soil('#6a4630', ['#80583e','#765036','#5a3a26'], ['#5a3a26','#7c543a','#644029','#6f4a33']) },
};
// 0 = cut away, 1 = outline, 2 = lit rim along the top, 4 = inside. Corners that face air on both sides are round.
function rim(x, y, m) {
  const M = T-1, u = m&1 ? y : 99, r = m&2 ? M-x : 99, d = m&4 ? M-y : 99, l = m&8 ? x : 99;
  for (const [a,b] of [[u,l],[u,r],[d,l],[d,r]]) if (a < 4 && b < 4) { const q = Math.hypot(3.5-a, 3.5-b); return q > 4.1 ? 0 : q > 2.9 ? 1 : 4; }
  if (Math.min(u, r, d, l) === 0) return 1;
  if ((m&16 && x+y===0) || (m&32 && M-x+y===0) || (m&64 && M-x+M-y===0) || (m&128 && x+M-y===0)) return 1;
  return u === 1 ? 2 : 4;
}
// turf: blades of different length hanging over the soil, now and then with a flower
const BLADE = [7,9,8,6,7,10,11,9,7,6,8,9,7,6,8,11,12,9,7,8,6,7,9,10,8,6,7,9,11,10,8,6], BUD = [[], [[9,4,'#ffffff','#ffd428'],[23,5,'#ffffff','#ffd428']], [[6,5,'#ff8cc0','#fff098'],[20,4,'#ffe448','#f08c18']]];
const soft = (name, m, v=0, turf=true) => { const t = MAT[name], g = turf && name === 'dirt' && m&1;
  return full((x, y) => { const k = rim(x, y, m); if (!k) return null;
    if (g) { const n = BLADE[(x+v*11)&31], o = m&8 && x === 0 || m&2 && x === 31;
      if (y < n) { if (k === 1 || o) return '#2a8c1c'; for (const [a,b,c,q] of BUD[v]) { const h = heart(x, y, a, b, c, q); if (h) return h; } return y < 3 ? '#c4fc58' : y === n-1 ? '#38a820' : (x+v*3)%4 === 0 && y < n-2 ? '#90ec38' : y < 6 ? '#74dc2c' : '#58c826'; }
      if (y === n && k === 4) return '#96561f'; }
    return k === 1 ? t.e[0] : k === 2 ? t.e[1] : t.f(x, y, v); }); };
const JOIN = {}; for (const k in MAT) JOIN[k] = true;
const edge = (name, m, v) => soft(name, m, v);

// hard blocks: one object per tile, outlined in a darker shade of itself, with a light top and left edge
const hard = (o, h, f) => full((x, y) => { const k = rim(x, y, 15); return k === 0 ? null : k === 1 ? o : (y === 1 || x === 1) ? h : f(x, y); });
const ROCK = [[7,7],[20,6],[28,14],[12,18],[23,22],[5,27],[15,30]];
const rock = extra => hard('#5a6472', '#e8eef4', (x, y) => { const e = extra?.(x, y); if (e) return e; let a = 1e9, b = 1e9, n = 0, s = 0; ROCK.forEach(([p,q], i) => { const d = Math.hypot(x-p, (y-q)*1.1); if (d < a) { b = a; a = d; n = i; s = x-p+y-q; } else if (d < b) b = d; }); return b-a < 1.2 ? '#76828f' : b-a < 2.8 && s < 0 ? '#dce4ea' : ['#a8b2bc','#b4bec8','#9ea8b4'][n%3]; });
// cut crystals set in the rock
const CRY = ['..kkk...','.khhak..','khwhaak.','khhaabk.','kaaabbk.','.kabbk..','..kkk...'], SET = [[4,4],[19,3],[12,12],[23,15],[4,20],[16,23]];
const ore = (w, h, a, b, k) => rock((x, y) => { for (const [p,q] of SET) { const c = CRY[y-q]?.[x-p]; if (c && c !== '.') return { w, h, a, b, k }[c]; } return null; });
const plank = (x, y) => { const p = y>>3, w = y&7, seam = [21,9,26,14][p], u = (x-seam+32)&31; if (w === 7) return '#8c5420'; if (u === 0) return '#8c5420'; if ((u === 3 || u === 29) && w === 3) return '#6a4420'; if (w === 0) return '#f8cc88'; const g = (x + p*9 + (w>>1)*5) & 31; return (w === 2 || w === 5) && g < 13 ? '#c88a44' : w === 4 && g > 15 && g < 24 ? '#f0bc74' : p&1 ? '#dca058' : '#e4aa62'; };
const bricks = (x, y) => { const p = y>>3, X = (x+(p&1?8:0))&31, n = X>>4, u = X&15, w = y&7; if (u === 15 || w === 7) return '#f0dcc4'; const c = [['#e0604c','#f88c74','#c84c3c'],['#d45440','#f07c64','#bc4434'],['#ea7058','#ff9c84','#d25844']][(p*2+n*5+(p>>1))%3]; return w === 0 || u === 0 ? c[1] : w === 6 ? c[2] : rnd(x>>1, y, 51) > .9 ? c[2] : c[0]; };
const bark = (x, y) => { if (x === 0 || x === 31) return '#6a4020'; if (x === 1) return '#d89c60'; const kn = Math.hypot((x-20)*1.3, y-17); if (kn < 5.6) return kn < 1.8 ? '#7a4a24' : kn < 3 ? '#c88c50' : kn < 4.4 ? '#8e5a30' : '#d89c60'; const s = Math.round(Math.sin(y*Math.PI/16 + (x>>3))*1.2), k = (x+s+32) & 7; return k === 0 ? '#80502a' : k === 1 ? '#cc9054' : k === 5 && (y+x*3)%13 < 7 ? '#94602f' : '#b07840'; };
const rows = (r, pal) => chunky((x, y) => pal[r[y]?.[x]] || null);
const LOCK = ['.....ssssss.....','....sWWwwwds....','...sWwssssdws...','...sWs....sds...','...sWs....sds...','...sWs....sds...','.oooooooooooooo.','oHHHHHHHHHHHHHHo','oHyyyyyyyyyyyyDo','oHyyyyyooyyyyyDo','oHyyyyooooyyyyDo','oHyyyyyooyyyyyDo','oHyyyyyooyyyyyDo','oHyyyyyyyyyyyyDo','oDDDDDDDDDDDDDDo','.oooooooooooooo.'];
const DOORR = ['..oooooooooooo..','..oWWWWWWWWWWo..','..oWnnnnnnnnWo..','..oWnbccnbcnwo..','..oWnccbnccnwo..','..oWnnnnnnnnwo..','..oWpppqpppqwo..','..oWphpqphpqwo..','..oWpppqpppqwo..','..oWpppqpyyqwo..','..oWphpqpyyqwo..','..oWpppqpppqwo..','..oWpppqphpqwo..','..oWphpqpppqwo..','..oWpppqpppqwo..','..owpppqpppqwo..'];
const TILES = {
  dirt:soft('dirt', 15, 0, false), grass:soft('dirt', 15), stone:rock(), wood:full((x, y) => { const k = rim(x, y, 15); return k === 0 ? null : k === 1 ? '#7a4618' : plank(x, y); }), bedrock:soft('bedrock', 15),
  sand:soft('sand', 15), brick:full(bricks), log:full(bark), leaves:soft('leaves', 15), ice:soft('ice', 15), snow:soft('snow', 15), cave:soft('cave', 15), lava:soft('lava', 15),
  glass:full((x, y) => { const k = rim(x, y, 15), m = Math.min(x, y, 31-x, 31-y); if (k === 0) return null; if (k === 1) return '#5cacd0'; if (m === 1) return '#ffffff'; if (m === 2) return '#b4e8f8'; const s = x+y; return (s > 17 && s < 23) || s === 25 || s === 26 ? [255,255,255,190] : [184,236,252,70]; }),
  marble:hard('#a89ca4', '#ffffff', (x, y) => { const e = x > 28 || y > 28, w = x + Math.sin(y*.45)*3 + y*.6, a = Math.abs(w%23-11), c = Math.abs((x*.5 - y + Math.sin(x*.5)*2 + 40)%27-13); return e ? '#dcd4d8' : a < .7 || c < .6 ? '#c4b8c4' : a < 1.6 ? '#e2dae0' : '#f8f4f4'; }),
  lantern:full((x, y) => { const k = rim(x, y, 15), m = Math.min(x, y, 31-x, 31-y); if (k === 0) return null; if (k === 1) return '#7a4618'; if (m < 5) return Math.hypot((x < 16 ? x : 31-x)-3, (y < 16 ? y : 31-y)-3) < 1.2 ? '#fff0a8' : m === 1 ? '#f8c878' : m === 4 ? '#9c6028' : '#d8984c'; const bar = x === 15 || x === 16 || y === 15 || y === 16, d = Math.hypot(x-15.5, y-15.5); return bar && d > 6 ? '#e09440' : d < 4 ? '#ffffff' : d < 7 ? '#fff8b8' : d < 10 ? '#ffe468' : '#ffc83c'; }),
  lock:rows(LOCK, { s:'#5c6874', W:'#ffffff', w:'#dce4ec', d:'#a4b0bc', o:'#8c5808', H:'#fff8b0', y:'#ffd430', D:'#e09c18' }),
  gold:ore('#ffffff','#fff080','#ffcc20','#e89810','#8c5c10'), ruby:ore('#ffffff','#ff9cb0','#f83c60','#c81c44','#7c1030'),
};
// crack overlays, three stages
const CRACK = [[8,8,7,5],[7,5,9,3],[8,8,10,9],[10,9,11,12],[8,8,5,9],[5,9,4,11],[9,3,8,1],[11,12,14,13],[10,9,13,8],[4,11,2,12],[5,9,3,7],[7,5,5,4],[8,1,8,0],[14,13,15,15],[13,8,15,6],[2,12,0,14],[3,7,0,6],[5,4,2,2],[4,11,6,14],[6,14,5,15],[9,3,12,2]];
[6,12,21].forEach((n, i) => {
  const m = new Set(); CRACK.slice(0,n).forEach(([a,b,c,d], q) => { [a,b,c,d] = [a,b,c,d].map(z => z*31/15); const k = Math.ceil(Math.max(Math.abs(c-a),Math.abs(d-b))); for (let j=0;j<=k;j++) { const X = Math.round(a+(c-a)*j/k), Y = Math.round(b+(d-b)*j/k + (rnd(j>>1, q, 3)-.5)*1.6); m.add(X+','+Y); if (q < 6) m.add(X+1+','+Y); } });
  TILES['crack'+(i+1)] = full((x,y) => m.has(x+','+y) ? [52,28,16,225] : m.has((x-1)+','+(y-1)) ? [255,244,214,130] : null);
});

// Forest layers. Horizontally tileable.
function pines(w, h, trees, pal, seed) {
  const d = new Uint8ClampedArray(w*h*4), P = pal.map(hex);
  trees.forEach(([cx, top, base], ti) => {
    const H = h-top, tier = Math.round(base*.42)+8;
    for (let y = top; y < h; y++) {
      const v = y-top, t = (v % tier)/tier, grow = Math.min(1, v/(H*.75));
      const hw = 2 + base*grow*(.62+.38*t);
      for (let dx = -Math.ceil(hw+3); dx <= hw+3; dx++) {
        const a = Math.abs(dx), jag = rnd((dx>>1)+ti*97, Math.floor((v+a*.55)/3), seed)*6;
        if (a > hw - jag + 2) continue;
        // drooping needles: bright at the tip of every bough, dark beneath
        const bough = (v*1.0 - a*.55 + 400 + rnd((dx>>2)+ti*31, 7, seed)*7) % (tier*.5) / (tier*.5);
        const n = rnd(dx+ti*53, v, seed+1), nd = ((dx*(dx<0?-1:1) + v*2) % 5) < 2 ? .13 : 0;
        let s = bough*.85 + nd + (n-.5)*.28 - (dx > hw*.25 ? .24 : 0) - (a > hw-2 ? .12 : 0);
        const k = s > .86 ? 3 : s > .58 ? 2 : s > .28 ? 1 : 0;
        const X = ((cx+dx)%w+w)%w; d.set([...P[k],255], (y*w+X)*4);
      }
    }
  });
  return { w, h, d };
}
const far = pines(384, 240, [[10,60,30],[62,36,36],[120,70,28],[170,30,38],[232,58,32],[286,40,36],[340,66,30]], ['#0c3029','#0f3a30','#134538','#174f3f'], 3);
const near = pines(512, 260, [[40,18,56],[175,60,44],[300,8,60],[420,50,46]], ['#06210f','#0b3a18','#135322','#1d702d'], 8);
const LAYERS = { far, near };

// ---------- door, seeds, trees, gems ----------
TILES.door = rows(DOORR, { o:'#6a4020', W:'#fffaf0', w:'#dcd2be', n:'#8c5828', b:'#f0fcff', c:'#7cc0e4', p:'#c08448', h:'#e0ac68', q:'#8c5828', y:'#f8c828' });
const sprite = (rows, pal) => image(rows[0].length, rows.length, (x, y) => pal[rows[y][x]]);
const dark = (h, f=.6) => hex(h).map(v => Math.round(v*f));
const SEED = ['.....oo.....','....ohbo....','...ohabbo...','..ohaabbbo..','.ohaaabbbdo.','.ohaaabbbdo.','oahaaabbbbdo','oaaaaabbbbdo','oaaaabbbbddo','.oaabbbbddo.','..oobbddoo..','....oooo....'];
const seed = c => sprite(SEED, { o:dark(c[1],.35), a:c[0], h:c[2], b:c[1], d:dark(c[1],.7) });
const STARS = [['...Y...','...Y...','YYYyYYY','.yyyyy.','..yyy..','.yy.yy.','.q...q.'],['..Y..','YYyYY','.yyy.','.y.y.'],['.Y.','YyY','.Y.']].map(r => sprite(r, { Y:'#fff6b0', y:'#ffd428', q:'#e89c10' }));
const GEM = ['..ooooo..','.ohhwaao.','ohhwaaabo','oaaaaabbo','.oaaabbo.','..oaabo..','...obo...','....o....'];
const GEMS = Object.fromEntries(Object.entries({ 1:['#f8d02c','#c08408','#fff09c'], 5:['#3c9cf4','#1c54b4','#a8dcff'], 10:['#f04848','#a01828','#ffb0a8'], 25:['#44d45c','#14842c','#b8ffb4'] }).map(([n,c]) => [n, sprite(GEM, { o:'#181018', a:c[0], b:c[1], h:c[2], w:'#ffffff' })]));
// stage 0..3 growing, 4 = ripe with n fruits
function tree(stage, c, n=0) {
  const st = Math.min(3, stage), cy = [26,21,16,13][st], rx = [3,6,10,14.5][st], ry = [2.2,4.5,8,11.5][st], tw = [0,0,1,2][st];
  const FR = [[6,8],[20,6],[12,16],[24,14],[14,4]].slice(0, stage>3 ? n : 0);
  const inC = (x, y) => { const u=(x-15.5)/rx, v=(y-cy)/ry; return u*u+v*v < 1 - (st>1 ? rnd(x>>1,y>>1,17)*.28 : 0); };
  const px = (x, y) => {
    for (const [a,b] of FR) { const u=x-a, v=y-b; if (u<-1||v<-1||u>6||v>6) continue; const e=(u<1||u>4)+(v<1||v>4); if (e===2) continue; return e ? dark(c[1],.4) : u<3&&v<3 ? c[2] : u>2&&v>2 ? c[1] : c[0]; }
    if (inC(x, y)) {
      if (!inC(x-2,y)||!inC(x+2,y)||!inC(x,y-2)||!inC(x,y+2)) return st ? '#0c3c10' : '#1c7014';
      const s = (x-15.5)/rx*.5+(y-cy)/ry*.7+(rnd(x>>1,y>>1,23)-.5)*.9; return s<-.45 ? '#7fdc34' : s<.05 ? '#44b024' : s<.5 ? '#2a8a1c' : '#176016';
    }
    if (y>=cy && y<T && x>=14-(tw>1?2:0) && x<=(tw>0?16:14)+(tw>1?2:0)) return st<2 ? '#3aa022' : x===14-(tw>1?2:0) ? '#3a2110' : x<16 ? '#a06838' : x===16 ? '#6f4524' : '#3a2110';
    return null;
  };
  return chunky((x, y) => px(x*2, y*2));
}

// ---------- pixel flags (15x10 plus outline) ----------
const FLAGS = {
  tr: { r:'#e4141e', d:'#b00c18', w:'#ffffff', rows:['rrrrrrrrrrrrrrr','rrrwwwrrrrrrrrr','rrwwwwwrrrrrrrr','rwwwrrrrrwrrrrr','rwwrrrrwwwrrrrr','rwwrrrrrwwwrrrr','rwwwrrrrwrrrrrr','rrwwwwwrrrrrrrr','rrrwwwrrrrrrrrr','ddddddddddddddd'] },
  az: { b:'#00a4dc', r:'#e8203c', g:'#3ca04c', w:'#ffffff', d:'#2a7a38', rows:['bbbbbbbbbbbbbbb','bbbbbbbbbbbbbbb','bbbbbbbbbbbbbbb','rrrrrwwwrrrrrrr','rrrrwwrrrwrrrrr','rrrrwwrrwwwrrrr','rrrrrwwwrwrrrrr','ggggggggggggggg','ggggggggggggggg','ddddddddddddddd'] },
};
for (const k in FLAGS) { const f = FLAGS[k]; FLAGS[k] = image(17, 12, (x, y) => x===0||y===0||x===16||y===11 ? ((x===0||x===16)&&(y===0||y===11) ? null : '#000000') : f[f.rows[y-1][x-1]]); }

// ---------- HUD, drawn pixel by pixel and emitted as crisp SVG rectangles ----------
class Px {
  constructor(w, h) { this.w = w; this.h = h; this.d = new Array(w*h).fill(null); }
  set(x, y, c) { if (c && x>=0 && y>=0 && x<this.w && y<this.h) this.d[y*this.w+x] = c; return this; }
  each(f) { for (let y=0;y<this.h;y++) for (let x=0;x<this.w;x++) this.set(x, y, f(x, y)); return this; }
  art(rows, X, Y, pal) { rows.forEach((r, j) => [...r].forEach((c, i) => this.set(X+i, Y+j, pal[c]))); return this; }
  svg() { const by = {}; for (let y=0;y<this.h;y++) for (let x=0;x<this.w;) { const c = this.d[y*this.w+x]; let n = 1; while (x+n<this.w && this.d[y*this.w+x+n] === c) n++; if (c) (by[c] ??= []).push(`M${x} ${y}h${n}v1h-${n}z`); x += n; }
    return `<svg xmlns="http://www.w3.org/2000/svg" viewBox="0 0 ${this.w} ${this.h}" shape-rendering="crispEdges">${Object.entries(by).map(([c, p]) => `<path fill="${c}" d="${p.join('')}"/>`).join('')}</svg>`; }
}
// steel frame: corners cut by the given number of pixels [tl, tr, br, bl]
function steel(n, cut, body='#1c2a36c8') {
  const M = n-1, depth = (x, y) => Math.min(x, y, M-x, M-y, x+y-cut[0], M-x+y-cut[1], M-x+M-y-cut[2], x+M-y-cut[3]);
  const band = y => ['#7cb0e0','#6c9ccc','#7898b8','#84949f','#8c8c8c','#887c74'][Math.floor(y/n*6)];
  return new Px(n, n).each((x, y) => { const k = depth(x, y); if (k < 0) return null; if (k === 0) return '#1a1c24'; const up = y < M-y && depth(x, y-1) < k, dn = y > M-y && depth(x, y+1) < k;
    return k === 1 ? up ? '#d8f0ff' : dn ? '#5c504c' : band(y) : k === 2 ? band(y) : k === 3 ? '#1a1c24' : k === 4 && depth(x, y-1) < 4 && y < n/2 ? '#0e161ed8' : body; });
}
const INK = { k:'#241c1c', h:'#fff8ec', a:'#e8d4c4', s:'#a89c9c', Y:'#fff098', y:'#f4c020', q:'#b87c10', b:'#6c4818' };
const flip = r => r.map(s => [...s].reverse().join(''));
const ARROW = ['.........kk','.......kkhk','.....kkhhak','...kkhhaaak','.kkhhaaaaak','khhaaaaaaak','khaaaaaaaak','.kksaaaaaak','...kkssaaak','.....kkssak','.......kksk','.........kk'];
const JUMP = ['......kk......','.....khhk.....','....khhaak....','...khhaaaak...','..khhaaaaaak..','.khhaaaaaaaak.','khhaaaaaaaaaak','kkkkaaaaaakkkk','...khaaaask...','...kkkkkkkk...','...khaaaask...','...kkkkkkkk...','...khaaaask...','...kkkkkkkk...'];
const FIST = ['......kkkkkkk...','....kkhhkhhaak..','..kkhhaakaaask..','kkhhaaakkkkkkkk.','khhaaaakhhkhhaak','khaaaaakaakaaask','khaaaaakaskkkkkk','khaaaaaakkkhhaak','khaaaaaaaakaaask','ksaaaaaaaakkkkk.','kkssaaaaaakhaak.','..kkssaaaskassk.','....kkkkkkkkkk..'];
const SPAN = ['..........kkk...','.........khhk...','........khhk....','.......khhk...k.','.......khak..khk','.......khaakkhak','.......khaahhaak','......khaaaaaak.'];
const WRENCH = [...SPAN, ...flip(SPAN).reverse()];
const cell = (rows, sel, pal, oy=0) => { const p = new Px(22, 22).each((x, y) => { const M = 21, k = Math.min(x, y, M-x, M-y), c = Math.min(x, M-x)+Math.min(y, M-y); if (c < 1) return null; if (k === 0 || c === 2 && k === 1) return k === 0 ? '#12263c' : '#8cd0ff'; if (k === 1) return y < 11 ? '#8cd0ff' : '#5ca4e4'; if (k === 2) return sel ? y < 11 ? '#fff060' : '#f0a818' : '#2c5c94'; if (k === 3 && sel) return '#7c4c08'; return y === 3 || x === 3 ? '#0e1620' : '#1c2a36'; }); if (rows) p.art(rows, 3, 3+oy, pal); return p.svg(); };
const small = (rows, pal=INK) => { const w = Math.max(...rows.map(r => r.length)); return steel(20, [2,2,2,2]).art(rows, (20-w)>>1, (20-rows.length)>>1, pal).svg(); };
const aqua = rows => new Px(17, 17).each((x, y) => { const M = 16, k = Math.min(x, y, M-x, M-y), c = Math.min(x, M-x)+Math.min(y, M-y); if (c < 2) return null; if (k === 0 || c === 2) return '#14485c'; if (k === 1) return '#b8f4fc'; return y < 8 ? '#6cc4dc' : '#3c90b0'; }).art(rows, 3, 3, { w:'#ffffff', k:'#14485c' }).svg();
const big = (rows, side) => steel(24, side === 'l' ? [2,2,2,5] : side === 'r' ? [2,2,5,2] : [2,2,2,2]).art(rows, (24-Math.max(...rows.map(r => r.length)))>>1, (24-rows.length)>>1, INK).svg();
const SKIN = { k:'#4a2408', h:'#ffd8a0', a:'#e0a05c', s:'#a86c34' }, IRON = { k:'#0c1014', h:'#ffffff', a:'#b4bcd0', s:'#788098' };
const UI = {
  left:big(ARROW, 'l'), right:big(flip(ARROW), 'r'), up:big(JUMP, 'l'), fist:big(FIST, 'r'),
  cellFist: s => cell(FIST, s, SKIN, 1), cellWrench: s => cell(WRENCH, s, IRON), cellBlank: s => cell(null, s),
  zoomIn:aqua(['...kkkkk...','...kwwwk...','...kwwwk...','kkkkwwwkkkk','kwwwwwwwwwk','kwwwwwwwwwk','kwwwwwwwwwk','kkkkwwwkkkk','...kwwwk...','...kwwwk...','...kkkkk...']), zoomOut:aqua(['','','','kkkkkkkkkkk','kwwwwwwwwwk','kwwwwwwwwwk','kwwwwwwwwwk','kkkkkkkkkkk']),
  shop:small(['.kkkkkkkkkk.','kYYYhhhhYYYk','kyyyaaaayyyk','kyyyaaaayyyk','kqqqssssqqqk','.kkkkkkkkkk.','.khhhhhhhak.','.khkkkkhhak.','.khkbbkhhak.','.khkbbkaaak.','.kkkkkkkkkk.']),
  chat:small(['.kkkkkkkkkk.','khhhhhhhhhhk','khaaaaaaaaak','khkkakkakkak','khkkakkakkak','khaaaaaaaaak','kssssssssssk','.kkkkhakkkk.','....khk.....','....kk......']),
  people:small(['.......kkk..','..kkk.khhak.','.khhakkaaak.','.khaak.kkk..','.kaask.hhhk.','..kkk.khaaak','.khhhk.haaak','khaaaak.aaak','khaaaak.aask','kaaaask.kkkk','kkkkkkk.....']),
  menu:small(['kkkkkkkkkkkk','khhhhhhhhhak','kaaaaaaaaask','kkkkkkkkkkkk','khhhhhhhhhak','kaaaaaaaaask','kkkkkkkkkkkk','khhhhhhhhhak','kaaaaaaaaask','kkkkkkkkkkkk']),
  handle:new Px(26, 11).each((x, y) => { const u = Math.min(x, 25-x), t = [5,3,2,1,1,0,0][u] ?? 0; if (y < t) return null; if (y === t || u === 0) return '#14485c'; if (y === t+1 || u === 1) return '#b8f4fc'; return y < 6 ? '#6cc4dc' : '#3c90b0'; }).art(['....ww....','...wwww...','..wwwwww..','..........','..wwwwww..','...wwww...','....ww....'], 8, 3, { w:'#ffffff' }).svg(),
};
// nine-slice skins for panels and text buttons: 12x12 art, 4px borders
const skin = (o, h, a, b, s, flat) => image(12, 12, (x, y) => { const M = 11, k = Math.min(x, y, M-x, M-y), c = Math.min(x, M-x)+Math.min(y, M-y); if (c < 1 || (c === 1 && o === h)) return null; if (k === 0 || c === 2 && k === 1) return o; if (k === 1) return y === 1 ? h : y === M-1 ? s : flat ? s : y < 6 ? a : b; return y < 6 ? a : b; });
const SKINS = { panel:skin('#0e1c2c','#8cd0ff','#22384e','#1c2e42','#5ca4e4',true), field:skin('#0e1c2c','#4c8cc4','#0c1620','#0c1620','#4c8cc4',true), blue:skin('#0c2444','#c8ecff','#58acf0','#3480cc','#1c5498'), green:skin('#0c3408','#d4ffb4','#6cd048','#40a42c','#1c6c18'), gold:skin('#4a2c08','#fff8b0','#e8b028','#c88818','#fff098',true), red:skin('#380c0c','#e8a0a0','#a05050','#803838','#542020'), grey:skin('#14181c','#8c98a4','#54606c','#444e58','#2c343c'), steel:skin('#1a1c24','#d8f0ff','#6c9ccc','#7c8c9c','#5c504c') };
const api = { T, JOIN, edge, TILES, LAYERS, FLAGS, GEMS, STARS, UI, SKINS, seed, tree };
if (typeof module !== 'undefined') module.exports = api; else root.ART = api;
})(this);
