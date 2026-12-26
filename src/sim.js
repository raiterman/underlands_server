// World rules. The server runs this for everyone; the browser runs the same file when playing offline.
(function (root) {
const T = 32, WW = 100, WH = 40, GY = 18, SPAWN = 50, DOOR = 13, BEDROCK = 4, SEED = 100, GEAR = 200, MAX = 200;
// hp = punches, grow = seconds, gem = most gems one break can give, c = [main, dark, light]
const ITEMS = {
  1:{ name:'Toprak', img:'dirt', hp:3, grow:15, gem:1, c:['#ad6020','#8c401c','#c88830'] },
  2:{ name:'Taş', img:'stone', hp:5, grow:25, gem:2, c:['#747c87','#5c646f','#a4acb4'] },
  3:{ name:'Ahşap', img:'wood', hp:4, grow:60, gem:4, c:['#bd8240','#5a3413','#dba45c'] },
  4:{ name:'Ana kaya', img:'bedrock', hp:Infinity },
  5:{ name:'Kum', img:'sand', hp:2, grow:35, gem:2, c:['#e2be6c','#b08440','#f6dc94'] },
  6:{ name:'Tuğla', img:'brick', hp:5, grow:75, gem:5, c:['#b8463a','#8a2c24','#cdb8a4'] },
  7:{ name:'Kütük', img:'log', hp:4, grow:45, gem:3, c:['#6f4524','#472a14','#8e5c32'] },
  8:{ name:'Yaprak', img:'leaves', hp:2, grow:50, gem:3, c:['#2c8a1c','#0c4a12','#7fdc34'] },
  9:{ name:'Buz', img:'ice', hp:3, grow:120, gem:7, c:['#a0dcf4','#5aa4cc','#eafcff'] },
  10:{ name:'Kar', img:'snow', hp:2, grow:90, gem:5, c:['#eaf0fa','#a0b4d0','#ffffff'] },
  11:{ name:'Altın cevheri', img:'gold', hp:6, grow:240, gem:15, c:['#f4c020','#b0740c','#fff08c'] },
  12:{ name:'Yakut cevheri', img:'ruby', hp:7, grow:420, gem:30, c:['#e02c4c','#8c1030','#ff9cac'] },
  13:{ name:'Kapı', img:'door', hp:Infinity },
  14:{ name:'Cam', img:'glass', hp:2, grow:150, gem:8, c:['#a8dcec','#5c9cb4','#f0fcff'] },
  15:{ name:'Mermer', img:'marble', hp:5, grow:180, gem:10, c:['#e4e0dc','#a49c9c','#ffffff'] },
  16:{ name:'Fener', img:'lantern', hp:3, grow:300, gem:20, c:['#ffc040','#5a3413','#fff4b0'] },
  17:{ name:'Mağara Duvarı', img:'cave', hp:3, grow:30, gem:1, bg:true, c:['#4a2a1c','#2c1810','#6a4030'] },
  18:{ name:'Lav', img:'lava', hp:4, grow:100, gem:5, c:['#f06414','#a01c08','#ffd040'] },
  20:{ name:'Dünya Kilidi', img:'lock', hp:6, lock:true, gem:0, c:['#f4c020','#b0740c','#fff29c'], info:'Bir dünyaya koyunca orası senin olur. Senden başkası blok kıramaz ve koyamaz.' },
  201:{ name:'Altın Kazma', wear:'hand', part:'pickaxe', rare:80, info:'Blokları iki kat hızlı kırar ve vurdukça yıldız saçar.' },
  204:{ name:'Kırmızı Şapka', wear:'head', part:'cap', rare:15, info:'Siperlikli kırmızı şapka.' },
  205:{ name:'Güneş Gözlüğü', wear:'face', part:'shades', rare:30, info:'Kapkara camlı havalı gözlük.' },
  206:{ name:'Kırmızı Tişört', wear:'shirt', tint:'red', parts:['torso','arm_l','arm_r'], rare:12, info:'Kısa kollu kırmızı tişört.' },
  207:{ name:'Mavi Tişört', wear:'shirt', tint:'blue', parts:['torso','arm_l','arm_r'], rare:12, info:'Kısa kollu mavi tişört.' },
  208:{ name:'Kot Pantolon', wear:'pants', tint:'jeans', parts:['pelvis','thigh_l','thigh_r','shin_l','shin_r'], rare:14, info:'Sağlam mavi kot.' },
  209:{ name:'Deri Bot', wear:'feet', tint:'boots', parts:['foot_l','foot_r'], rare:16, info:'Koyu kahverengi bot.' },
  202:{ name:'Kral Tacı', wear:'head', part:'crown', rare:120, info:'Başında parlayan altın taç.' },
  203:{ name:'Melek Kanadı', wear:'back', part:'wings', rare:200, info:'Havadayken bir kez daha zıplatır.' },
};
const RECIPES = [[1,2,5],[1,5,7],[1,7,8],[2,7,3],[2,5,6],[5,8,10],[2,10,9],[5,6,11],[9,11,12],[5,9,14],[2,9,15],[11,14,16],[5,18,14]];
// gives: [item, count]; seeds: that many random starter seeds
const SHOP = [
  { id:'pickaxe', cat:'one', price:5, gives:[201,1] }, { id:'lock', cat:'lock', price:100, gives:[20,1] },
  { id:'seeds', cat:'pack', price:10, name:'Tohum Paketi', info:'İçinden rastgele 5 tohum çıkar: toprak, taş, kum, kütük veya yaprak.', seeds:5 },
  { id:'cave', cat:'pack', price:8, gives:[17,20] }, { id:'glass', cat:'pack', price:15, gives:[14,20] }, { id:'marble', cat:'pack', price:20, gives:[15,20] }, { id:'lantern', cat:'pack', price:30, gives:[16,10] },
  { id:'cap', cat:'wear', price:15, gives:[204,1] }, { id:'shades', cat:'wear', price:20, gives:[205,1] }, { id:'red', cat:'wear', price:12, gives:[206,1] }, { id:'blue', cat:'wear', price:12, gives:[207,1] }, { id:'jeans', cat:'wear', price:14, gives:[208,1] }, { id:'boots', cat:'wear', price:10, gives:[209,1] },
  { id:'crown', cat:'one', price:25, gives:[202,1] }, { id:'wings', cat:'one', price:75, gives:[203,1] }];
const mix = (a, b) => (RECIPES.find(r => (r[0]===a&&r[1]===b)||(r[0]===b&&r[1]===a)) || [])[2];
const isSeed = n => n > SEED && n < GEAR;
const isItem = n => Number.isInteger(n) && (n > GEAR ? !!ITEMS[n]?.wear : n > SEED ? !!ITEMS[n-SEED]?.grow : !!(ITEMS[n]?.grow || ITEMS[n]?.lock));
const solid = k => k > 0 && k !== DOOR;
const ACTS = ['punch','wave','hurt','death'];

// maps are saved as one base-36 character per tile; older saves are plain number arrays
const unpack = m => Uint8Array.from(m, c => typeof c === 'string' ? parseInt(c, 36) : c);

class World {
  // send(playerId, message) delivers to one player
  constructor(send, save, now = Date.now, rand = Math.random, name = 'START', profiles) {
    this.name = name;
    this.send = send; this.now = now; this.rand = rand;
    this.players = new Map(); this.trees = new Map(); this.drops = new Map(); this.dmg = new Map(); this.profiles = {}; this.nextDrop = 1; this.dirty = false;
    if (save && save.map && save.map.length === WW*WH) {
      this.map = unpack(save.map); this.owner = save.owner || null; this.touched = true;
      this.bg = save.bg ? unpack(save.bg) : this.map.map((k, i) => i >= GY*WW ? 17 : 0); this.trees = new Map(save.trees); this.drops = new Map(save.drops.map(d => [d.id, d])); this.profiles = save.profiles || {};
      this.nextDrop = Math.max(0, ...this.drops.keys())+1;
    } else this.generate();
    if (profiles) this.profiles = profiles;
  }
  toJSON() { const s = a => Array.from(a, k => k.toString(36)).join(''); return { map:s(this.map), bg:s(this.bg), owner:this.owner, trees:[...this.trees], drops:[...this.drops.values()] }; }
  generate() {
    this.owner = null; this.touched = false; this.bg = new Uint8Array(WW*WH).fill(17, GY*WW);
    const m = this.map = new Uint8Array(WW*WH), r = this.rand;
    for (let y = GY; y < WH; y++) for (let x = 0; x < WW; x++) {
      const deep = (y-GY)/(WH-GY), q = r();
      m[y*WW+x] = y >= WH-2 ? BEDROCK : deep > .5 && q < .012 ? 12 : deep > .3 && q < .035 ? 11 : deep > .5 && q < .075 ? 18 : y > GY+1 && q < .1+deep*.3 ? 2 : 1;
    }
    m[(GY-1)*WW+SPAWN] = DOOR; m[GY*WW+SPAWN] = BEDROCK;
  }
  at(i, j) { return i<0||i>=WW||j>=WH ? BEDROCK : j<0 ? 0 : this.map[j*WW+i]; }
  cast(msg) { for (const id of this.players.keys()) this.send(id, msg); }
  treeMsg(key) { const t = this.trees.get(key); return t ? { t:'tree', key, k:t.k, n:t.n, mixed:t.mixed, rem:Math.max(0, t.end-this.now()), total:ITEMS[t.k].grow*1000 } : { t:'tree', key, k:0 }; }
  pub(p) { return { id:p.id, name:p.name, flag:p.flag, s:p.s, wear:p.prof.worn }; }

  join(id, token, flag, named) {
    if (this.players.has(id)) return;
    const valid = typeof token === 'string' && /^[a-z0-9-]{16,64}$/i.test(token);
    // a second tab with the same identity becomes its own guest
    if (!valid || [...this.players.values()].some(p => p.token === token)) token = Array.from({length:4}, () => Math.floor(this.rand()*2**32).toString(16).padStart(8,'0')).join('');
    const prof = Object.hasOwn(this.profiles, token) ? this.profiles[token] : (this.profiles[token] = { inv:{}, gems:0 }); prof.seen = this.now(); prof.worn ??= {};
    const names = new Set([...this.players.values()].map(p => p.name)); let name = 'Guest'; for (let n = 2; names.has(name); n++) name = 'Guest'+n; if (named) name = named;
    const p = { id, token, name, prof, flag:flag==='az'?'az':'tr', x:SPAWN*T+16, y:GY*T, cool:0 };
    p.s = [p.x, p.y, 0, 0, 0, 1, '', 0, 0];
    this.cast({ t:'join', p:this.pub(p) }); this.players.set(id, p);
    this.send(id, { t:'welcome', id, token, name, world:this.name, owner:this.owner?.name, mine:this.owner?.token === token, map:[...this.map], bg:[...this.bg], trees:[...this.trees.keys()].map(k => this.treeMsg(k)), drops:[...this.drops.values()], players:[...this.players.values()].filter(q => q !== p).map(q => this.pub(q)), inv:prof.inv, gems:prof.gems, wear:prof.worn });
    this.dirty = true;
  }
  leave(id) { const p = this.players.get(id); if (p && !p.prof.gems && !Object.keys(p.prof.inv).length) delete this.profiles[p.token]; if (this.players.delete(id)) this.cast({ t:'leave', id }); }
  say(p, s) { this.send(p.id, { t:'msg', s }); }
  wear(p) { this.dirty = true; this.cast({ t:'wear', id:p.id, wear:p.prof.worn }); }
  bag(p) { const w = p.prof.worn; let off = false; for (const k in w) if (!p.prof.inv[w[k]]) { delete w[k]; off = true; } if (off) this.wear(p); this.dirty = true; this.send(p.id, { t:'inv', inv:p.prof.inv, gems:p.prof.gems }); }

  handle(id, m) {
    const p = this.players.get(id); if (!p || !m) return;
    if (m.t === 'p' && Array.isArray(m.s)) {
      const [x, y, vx, vy, f, g, a, aim, seq] = m.s;
      if (![x, y, vx, vy, aim, seq].every(Number.isFinite) || x<0 || x>WW*T || y<-4000 || y>WH*T) return;
      p.x = x; p.y = y; p.s = [x, y, vx, vy, f?1:0, g?1:0, ACTS.includes(a)?a:'', Math.max(-90, Math.min(90, aim)), seq]; p.moved = true;
    } else if (m.t === 'flag') { if (m.flag==='az'||m.flag==='tr') { p.flag = m.flag; this.cast({ t:'flag', id, flag:p.flag }); } }
    else if (m.t === 'chat') {
      const now = this.now(); if (typeof m.s !== 'string' || now < (p.talk||0)) return;
      const s = m.s.replace(/[\p{C}\s]+/gu, ' ').trim().slice(0, 90); if (!s) return;
      p.talk = now+700; this.cast({ t:'chat', id, name:p.name, s });
    } else if (m.t === 'buy') {
      const s = SHOP.find(s => s.id === m.id), inv = p.prof.inv; if (!s) return;
      const gear = s.gives && ITEMS[s.gives[0]].wear;
      if (gear && inv[s.gives[0]]) return this.say(p, 'Bu eşya zaten sende var');
      if (s.gives && (inv[s.gives[0]]||0)+s.gives[1] > MAX) return this.say(p, 'Envanterinde yer yok');
      if (p.prof.gems < s.price) return this.say(p, `${s.price-p.prof.gems} gem daha lazım`);
      p.prof.gems -= s.price; const got = {}, give = (k, n) => { inv[k] = Math.min(MAX, (inv[k]||0)+n); got[k] = (got[k]||0)+n; };
      if (s.gives) give(...s.gives); else for (let n = 0; n < s.seeds; n++) give(SEED+[1,2,5,7,8][Math.floor(this.rand()*5)], 1);
      if (gear) { p.prof.worn[gear] = s.gives[0]; this.wear(p); }
      this.bag(p); this.send(p.id, { t:'bought', got });
    } else if (m.t === 'wear') {
      const I = isItem(m.item) && ITEMS[m.item], w = p.prof.worn; if (!I || !I.wear || !p.prof.inv[m.item]) return;
      if (w[I.wear] === m.item) delete w[I.wear]; else w[I.wear] = m.item; this.wear(p);
    } else if (m.t === 'trash') {
      const inv = p.prof.inv, { item, n } = m; if (!isItem(item) || !Number.isInteger(n) || n < 1 || !(inv[item] >= n)) return;
      inv[item] -= n; if (!inv[item]) delete inv[item]; this.bag(p);
    } else if (m.t === 'toss') {
      const inv = p.prof.inv, item = m.item, n = m.n; if (!isItem(item) || !Number.isInteger(n) || n < 1 || !(inv[item] >= n)) return;
      const i = Math.floor(p.x/T)+(p.s[4] ? 1 : -1), j = Math.floor((p.y-15)/T);
      if (j < 0 || i < 0 || i >= WW || solid(this.at(i, j))) return this.say(p, 'Önünde yer yok');
      inv[item] -= n; if (!inv[item]) delete inv[item]; this.drop(i, j, item, n, i*T+16+(p.s[4] ? 6 : -6)); this.bag(p);
    }
    else if (m.t === 'hit' || m.t === 'use') {
      const { i, j } = m, now = this.now();
      if (!Number.isInteger(i) || !Number.isInteger(j) || i<0 || i>=WW || j<0 || j>=WH || now < p.cool) return;
      if (Math.hypot(i*T+16-p.x, j*T+16-(p.y-15)) > T*3.4) return;
      p.cool = now+150;
      if (this.owner && this.owner.token !== p.token) { if (now > (p.told||0)) { p.told = now+1500; this.say(p, `Bu dünya kilitli. Sahibi: ${this.owner.name}`); } return; }
      if (m.t === 'hit') this.hit(p, i, j); else this.use(p, i, j, m.item);
    }
  }
  drop(i, j, item, n, x) {
    this.touched = true; const d = { id:this.nextDrop++, x:x ?? i*T+16+Math.round(this.rand()*18-9), y:0, item, n, from:j*T+16 };
    d.y = this.rest(i, j); d.born = this.now(); this.drops.set(d.id, d); this.cast({ t:'drop', d });
    if (this.drops.size > 500) { const old = this.drops.keys().next().value; this.drops.delete(old); this.cast({ t:'take', d:old }); }
  }
  rest(i, j) { while (j < WH-1 && !solid(this.at(i, j+1))) j++; return (j+1)*T-7; }
  resettle(i) { for (const d of this.drops.values()) if (Math.floor(d.x/T) === i) { const j = Math.floor(d.y/T); if (solid(this.at(i, j))) continue; const y = this.rest(i, j); if (y !== d.y) { d.from = d.y; d.y = y; this.cast({ t:'drop', d }); } } }
  gems(i, j, max, chance) { if (this.rand() < chance) this.drop(i, j, 'gem', 1+Math.floor(this.rand()*max)); }

  hit(p, i, j) {
    const key = j*WW+i, tree = this.trees.get(key), wall = !tree && !this.map[key], k = tree ? tree.k : this.map[key] || this.bg[key], now = this.now();
    if (!k) return;
    if (!tree && !ITEMS[k].grow && !ITEMS[k].lock) { if (k === BEDROCK) this.say(p, 'Ana kaya kırılamaz'); return; }
    if (!tree && !wall && this.trees.has(key-WW)) return this.say(p, 'Önce üstündeki ağacı kaldır');
    if (tree && tree.end <= now) {
      this.trees.delete(key); this.cast({ t:'tree', key, k:0, by:p.id, harvest:k });
      this.drop(i, j, k, tree.n); if (this.rand() < .3) this.drop(i, j, SEED+k, 1); this.gems(i, j, ITEMS[k].gem+1, .7); this.dirty = true; return;
    }
    const old = this.dmg.get(key), n = (old && now-old.at < 4000 ? old.n : 0)+(p.prof.worn.hand === 201 ? 2 : 1), hp = tree ? 4 : ITEMS[k].hp;
    if (n < hp) { this.dmg.set(key, { n, at:now }); this.cast({ t:'dmg', key, n, hp, k, by:p.id }); return; }
    this.dmg.delete(key); this.dirty = this.touched = true;
    if (tree) { this.trees.delete(key); this.cast({ t:'tree', key, k:0, harvest:k }); if (this.rand() < .5) this.drop(i, j, SEED+k, 1); return; }
    if (wall) { this.bg[key] = 0; this.cast({ t:'bg', key, k:0, was:k, by:p.id }); if (this.rand() < .2) this.drop(i, j, SEED+k, 1); if (this.rand() < .2) this.drop(i, j, k, 1); this.gems(i, j, 1, .3); return; }
    this.map[key] = 0; this.cast({ t:'tile', key, k:0, was:k, by:p.id }); this.resettle(i);
    if (ITEMS[k].lock) { this.owner = null; this.cast({ t:'owner' }); return this.drop(i, j, k, 1); }
    if (this.rand() < .27) this.drop(i, j, SEED+k, 1);
    if (this.rand() < .25) this.drop(i, j, k, 1);
    this.gems(i, j, ITEMS[k].gem, .5);
  }
  use(p, i, j, item) {
    const inv = p.prof.inv; if (!isItem(item) || !(inv[item] > 0)) return;
    const key = j*WW+i, tree = this.trees.get(key), now = this.now(), spend = () => { if (!--inv[item]) delete inv[item]; this.bag(p); };
    if (item > GEAR) return;
    if (item > SEED) {
      const k = item-SEED;
      if (tree) {
        if (tree.end <= now) return this.say(p, 'Bu ağaç büyümüş, önce topla');
        if (tree.mixed) return this.say(p, 'Bu ağaç zaten karıştırılmış');
        const r = mix(tree.k, k); if (!r) return this.say(p, tree.k === k ? 'Farklı bir tohumla karıştır' : 'Bu iki tohum karışmıyor');
        this.trees.set(key, { k:r, end:now+ITEMS[r].grow*1000, n:tree.n, mixed:true }); this.say(p, `Karıştı: ${ITEMS[r].name} ağacı!`);
      } else {
        if (this.map[key]) return; if (!solid(this.at(i, j+1))) return this.say(p, 'Tohum bir bloğun üstüne ekilir');
        this.trees.set(key, { k, end:now+ITEMS[k].grow*1000, n:2+Math.floor(this.rand()*4), mixed:false });
      }
      this.cast(this.treeMsg(key)); return spend();
    }
    const I = ITEMS[item]; if (this.map[key] || tree || (I.bg && this.bg[key])) return;
    if (I.lock && this.name === 'START') return this.say(p, 'START herkese açık, kilitlenemez. Kendi dünyanı aç!');
    if (I.lock && this.owner) return this.say(p, 'Bu dünyanın zaten bir kilidi var');
    if (![[1,0],[-1,0],[0,1],[0,-1]].some(([a,b]) => this.at(i+a, j+b) || (i+a>=0 && i+a<WW && j+b>=0 && j+b<WH && this.bg[(j+b)*WW+i+a]))) return;
    if (I.bg) { this.bg[key] = item; this.touched = true; this.dmg.delete(key); this.cast({ t:'bg', key, k:item }); return spend(); }
    for (const q of this.players.values()) if (i*T < q.x+9 && i*T+T > q.x-9 && j*T < q.y-.5 && j*T+T > q.y-29) return;
    this.map[key] = item; this.dmg.delete(key); this.cast({ t:'tile', key, k:item }); this.touched = true; spend();
    if (I.lock) { this.owner = { token:p.token, name:p.name }; for (const q of this.players.values()) this.send(q.id, { t:'owner', name:p.name, mine:q === p }); }
  }
  // call about 15 times a second
  tick() {
    const now = this.now(), moved = [...this.players.values()].filter(p => p.moved);
    if (moved.length && this.players.size > 1) this.cast({ t:'ps', l:moved.map(p => [p.id, p.s]) });
    for (const p of moved) p.moved = false;
    for (const p of this.players.values()) { let got = false;
      for (const d of this.drops.values()) {
        if (now-d.born < 350 || Math.abs(d.x-p.x) > 20 || Math.abs(d.y-(p.y-12)) > 24) continue;
        if (d.item === 'gem') p.prof.gems += d.n;
        else { const have = p.prof.inv[d.item]||0; if (have+d.n > MAX) continue; p.prof.inv[d.item] = have+d.n; }
        this.drops.delete(d.id); this.cast({ t:'take', d:d.id, by:p.id }); got = true;
      }
      if (got) this.bag(p);
    }
  }
}
// Everything outside a single world: who is connected, which worlds exist, shared profiles.
class Hub {
  constructor(send, save, now = Date.now, rand = Math.random) {
    this.send = send; this.now = now; this.rand = rand; this.conns = new Map(); this.worlds = new Map(); this.profiles = save?.profiles || {};
    const list = save?.worlds || (save?.map ? { START:save } : {});        // older saves held one world
    for (const n in list) this.worlds.set(n, this.make(n, list[n]));
  }
  make(n, save) { return new World(this.send, save, this.now, this.rand, n, this.profiles); }
  get dirty() { return this.d || [...this.worlds.values()].some(w => w.dirty); }
  set dirty(v) { this.d = v; for (const w of this.worlds.values()) w.dirty = v; }
  toJSON() { return { profiles:this.profiles, worlds:Object.fromEntries([...this.worlds].filter(([, w]) => w.touched)) }; }
  lobby(id) { const l = [...this.worlds.values()].map(w => ({ n:w.name, c:w.players.size, o:w.owner?.name })).sort((a, b) => b.c-a.c).filter(w => w.c || w.n === 'START').slice(0, 12); if (!l.some(w => w.n === 'START')) l.push({ n:'START', c:0 }); this.send(id, { t:'lobby', l }); }
  out(id) { const c = this.conns.get(id), w = c?.world; if (!w) return; c.world = null; w.leave(id); if (w.dirty) this.d = true; if (!w.players.size && !w.touched) this.worlds.delete(w.name); }
  leave(id) { this.out(id); this.conns.delete(id); }
  handle(id, m) {
    const c = this.conns.get(id);
    if (m.t === 'hi') {
      if (c) return; const all = [...this.conns.values()]; let token = m.token;
      if (typeof token !== 'string' || !/^[a-z0-9-]{16,64}$/i.test(token) || all.some(o => o.token === token)) token = Array.from({length:4}, () => Math.floor(this.rand()*2**32).toString(16).padStart(8,'0')).join('');
      let name = 'Guest'; for (let n = 2; all.some(o => o.name === name); n++) name = 'Guest'+n;
      this.conns.set(id, { token, name, flag:m.flag, world:null }); this.send(id, { t:'hello', token, name }); return this.lobby(id);
    }
    if (!c) return;
    if (m.t === 'enter') {
      const n = typeof m.w === 'string' ? m.w.toUpperCase() : ''; if (!/^[A-Z0-9]{1,16}$/.test(n)) return this.send(id, { t:'msg', s:'Dünya adı harf ve rakamdan oluşmalı' });
      let w = this.worlds.get(n); if (!w && this.worlds.size >= 200) return this.send(id, { t:'msg', s:'Sunucuda yeni dünya için yer yok' });
      this.out(id); w = this.worlds.get(n) || this.make(n); this.worlds.set(n, w); c.world = w; return w.join(id, c.token, c.flag, c.name);
    }
    if (m.t === 'exit' || m.t === 'lobby') { if (m.t === 'exit') this.out(id); return this.lobby(id); }
    if (m.t === 'flag') c.flag = m.flag;
    c.world?.handle(id, m);
  }
  tick() { for (const w of this.worlds.values()) if (w.players.size) w.tick(); }
}
const api = { Hub, T, WW, WH, GY, SPAWN, DOOR, BEDROCK, SEED, ITEMS, RECIPES, SHOP, GEAR, isSeed, mix, solid, World };
if (typeof module !== 'undefined') module.exports = api; else root.SIM = api;
})(this);
