// node test.js : checks the world rules, then two real clients against a temporary server.
const assert = require('assert'), { spawn } = require('child_process'), fs = require('fs'), os = require('os'), path = require('path');
const S = require('./src/sim.js'), { World, WW, GY, SEED, ITEMS, mix } = S;
let now = 1e6, out = []; const w = new World((id, m) => out.push([id, m]), null, () => now);
w.join(1, '', 'tr'); w.join(2, '', 'az'); const p = w.players.get(1), inv = p.prof.inv, msgs = () => out.filter(o => o[1].t==='msg'&&o[0]===1).map(o => o[1].s);
assert.deepEqual([p.name, w.players.get(2).name], ['Guest','Guest2']); assert.deepEqual(inv, {});
const i = 52, j = GY-1, key = j*WW+i, go = (t, item, jj=j) => { now += 200; w.handle(1, { t, i, j:jj, item }); };
w.map[(j+1)*WW+i] = 1;
go('use', SEED+1); assert(!w.trees.size, 'cannot plant what you do not have');
inv[SEED+1] = 2; inv[SEED+2] = 2; go('use', SEED+1); assert.equal(w.trees.get(key).k, 1); assert.equal(inv[SEED+1], 1);
go('use', SEED+1); assert.equal(inv[SEED+1], 1, 'same seed is not consumed');
go('use', SEED+2); assert.equal(w.trees.get(key).k, 5); assert.equal(w.trees.get(key).end, now+35000);
go('use', SEED+2); assert.equal(inv[SEED+2], 1, 'mixed trees cannot be mixed twice');
go('hit', 0, j+1); assert.equal(w.map[(j+1)*WW+i], 1); assert(msgs().at(-1).includes('ağacı'));
now += 36000; go('hit'); assert(!w.trees.size); assert([...w.drops.values()].some(d => d.item === 5 && d.n >= 2));
w.handle(1, { t:'p', s:[i*32+16, GY*32, 0,0,0,1,'',0,1] }); now += 500; w.tick(); assert(inv[5] >= 2, 'harvest picked up');
w.handle(1, { t:'p', s:[(i-2)*32, GY*32, 0,0,0,1,'',0,1] }); const sand = inv[5]; go('use', 5); assert.equal(w.map[key], 5); assert.equal(inv[5], sand-1);
go('hit'); go('hit'); assert.equal(w.map[key], 0);
now += 200; w.handle(1, { t:'hit', i:90, j:GY }); assert(!w.dmg.has(GY*WW+90), 'out of reach');
for (const bad of [{t:'use',i,j,item:'__proto__'},{t:'use',i,j,item:4},{t:'hit',i:-1,j},{t:'hit',i:1.5,j},{t:'p',s:[NaN]},{t:'p'}]) { now += 200; w.handle(1, bad); }
const got = new Set([1,2,17,18]); for (let n = 0; n < 9; n++) for (const [a,b,r] of S.RECIPES) if (got.has(a)&&got.has(b)) got.add(r); assert.equal(got.size, 16, 'every block reachable from dirt and stone'); assert.equal(mix(2,1), 5);
w.handle(1,{t:'chat',s:'  selam\n\u0000 <b>  '}); assert.equal(out.at(-1)[1].s, 'selam <b>'); const c0 = out.length; w.handle(1,{t:'chat',s:'spam'}); assert.equal(out.length, c0); now += 800; w.handle(1,{t:'chat',s:{}}); assert.equal(out.length, c0);
inv[7] = 5; w.map[(GY-1)*WW+Math.floor(p.x/32)-1] = 0; for (const n of [6,-1,1.5]) w.handle(1,{t:'toss',item:7,n}); assert.equal(inv[7], 5); w.handle(1,{t:'toss',item:7,n:5}); assert(!inv[7]); assert.equal([...w.drops.values()].at(-1).n, 5); now += 500; w.tick(); assert(!inv[7], 'thrown items are not picked straight back up');
{ const a = w.players.get(1), say = m => { now += 200; w.handle(1, m); }; a.prof.gems = 4; say({ t:'buy', id:'pickaxe' }); assert(!a.prof.inv[201]); a.prof.gems = 12; say({ t:'buy', id:'pickaxe' });
assert.equal(a.prof.gems, 7); assert.equal(a.prof.worn.hand, 201); say({ t:'buy', id:'pickaxe' }); assert.equal(a.prof.gems, 7, 'gear is only sold once'); say({ t:'buy', id:'nope' });
w.map[GY*WW+i] = 2; w.trees.clear(); for (let h=0;h<3;h++) { assert.equal(w.map[GY*WW+i], 2); say({ t:'hit', i, j:GY }); } assert.equal(w.map[GY*WW+i], 0, 'five-hit stone breaks in three');
say({ t:'use', i, j:GY, item:201 }); assert.equal(w.map[GY*WW+i], 0); say({ t:'wear', item:202 }); assert(!a.prof.worn.head); say({ t:'wear', item:201 }); assert(!a.prof.worn.hand); say({ t:'wear', item:201 }); say({ t:'trash', item:201, n:1 }); assert(!a.prof.worn.hand && !a.prof.inv[201]);
a.prof.gems = 10; const n0 = Object.values(a.prof.inv).reduce((x,y)=>x+y,0); say({ t:'buy', id:'seeds' }); assert.equal(Object.values(a.prof.inv).reduce((x,y)=>x+y,0), n0+5); }
{ // cave wall, locks and separate worlds
let t = 5e6, sent = []; const h = new S.Hub((id, m) => sent.push([id, m]), null, () => t), say = (id, m) => { t += 200; h.handle(id, m); }, last = (id, k) => sent.filter(o => o[0]===id && o[1].t===k).at(-1)?.[1];
say(1,{t:'hi'}); say(2,{t:'hi'}); say(1,{t:'enter',w:'kale'}); say(2,{t:'enter',w:'../x'}); assert(!last(2,'welcome')); say(2,{t:'enter',w:'KALE'}); assert.equal(last(2,'welcome').world, 'KALE'); assert.equal(last(2,'welcome').players.length, 1);
const W = h.worlds.get('KALE'), A = W.players.get(1), k2 = GY*WW+52; A.prof.inv[20] = 2; W.map[k2] = 1; for (let n=0;n<3;n++) say(1,{t:'hit',i:52,j:GY}); assert.equal(W.map[k2], 0); assert.equal(W.bg[k2], 17); for (let n=0;n<3;n++) say(1,{t:'hit',i:52,j:GY}); assert.equal(W.bg[k2], 0);
say(1,{t:'use',i:51,j:GY-1,item:20}); assert.equal(W.owner.name, 'Guest'); say(1,{t:'use',i:53,j:GY-1,item:20}); assert.equal(A.prof.inv[20], 1);
const m0 = W.map.join(); for (let n=0;n<8;n++) say(2,{t:'hit',i:51,j:GY}); assert.equal(W.map.join(), m0); assert(last(2,'msg').s.includes('kilitli')); assert(!JSON.stringify(sent.filter(o => o[0]===2)).includes(A.token), 'owner token stays private');
const H2 = new S.Hub(()=>{}, JSON.parse(JSON.stringify(h)), () => t); assert.equal(H2.worlds.get('KALE').owner.token, A.token); assert.equal(H2.worlds.get('KALE').bg.join(), W.bg.join());
for (let n=0;n<6;n++) say(1,{t:'hit',i:51,j:GY-1}); assert(!W.owner); say(1,{t:'exit'}); assert(!W.players.has(1)); say(1,{t:'enter',w:'BOS'}); say(1,{t:'exit'}); assert(!h.worlds.has('BOS'), 'untouched worlds are dropped');
A.prof.inv[20] = 1; say(1,{t:'enter',w:'START'}); say(1,{t:'use',i:51,j:GY-1,item:20}); assert(!h.worlds.get('START').owner);
const old = new S.Hub(()=>{}, { map:[...W.map], trees:[], drops:[], profiles:{ x:{ inv:{ 1:3 }, gems:4 } } }); assert.equal(old.worlds.get('START').map.join(), W.map.join()); assert.equal(old.profiles.x.gems, 4); }
let gems = 0; const N = 4000, wr = new World(()=>{}, null, () => now); wr.join(1,'','tr'); for (let n=0;n<N;n++) { const k = (GY)*WW+51; wr.map[k] = 1; wr.drops.clear(); for (let h=0;h<3;h++) { now += 200; wr.handle(1,{t:'hit',i:51,j:GY}); } gems += [...wr.drops.values()].some(d => d.item==='gem'); }
assert(gems/N > .45 && gems/N < .55); const back = new World(()=>{}, JSON.parse(JSON.stringify(w)), () => now); assert.deepEqual([...back.map], [...w.map]);
console.log('kurallar tamam');
(async () => {
  const dir = fs.mkdtempSync(path.join(os.tmpdir(), 'oyun-')), port = 18000+Math.floor(Math.random()*9000), env = { ...process.env, PORT:port, HOST:'127.0.0.1', DATA:path.join(dir,'w.json') };
  const start = () => new Promise(r => { const c = spawn(process.execPath, [path.join(__dirname,'server.js')], { env }); c.stdout.once('data', () => r(c)); c.stderr.pipe(process.stderr); });
  const { WebSocket } = globalThis, wait = ms => new Promise(r => setTimeout(r, ms));
  const client = (token='', origin=`http://127.0.0.1:${port}`) => new Promise((r, no) => { const ws = new WebSocket(`ws://127.0.0.1:${port}/ws`, { headers:{ origin } }), l = []; ws.onerror = () => no(new Error('refused')); ws.onmessage = e => { const m = JSON.parse(e.data); l.push(m); if (m.t==='welcome') r({ ws, l, me:m, say:o => ws.send(JSON.stringify(o)) }); }; ws.onopen = () => { ws.send(JSON.stringify({ t:'hi', token, flag:'tr' })); ws.send(JSON.stringify({ t:'enter', w:'start' })); }; });
  let srv = await start();
  try {
    await assert.rejects(client('', 'http://evil.example'));
    const a = await client(), b = await client(a.me.token); assert.notEqual(a.me.token, b.me.token); assert.equal(b.me.name, 'Guest2');
    a.say({ t:'p', s:[51*32, GY*32, 5, 0, 1, 1, '', 0, 1] }); for (let n=0;n<3;n++) { a.say({ t:'hit', i:52, j:GY }); await wait(220); }
    if (a.me.map[GY*WW+52] === 1) assert(b.l.some(m => m.t==='tile' && m.key===GY*WW+52 && m.k===0), 'b sees a break the block');
    assert(b.l.some(m => m.t==='ps' && m.l[0][0]===a.me.id)); a.ws.close(); await wait(200); assert(b.l.some(m => m.t==='leave'));
    srv.kill('SIGTERM'); await wait(400); srv = await start(); const c = await client(); assert.equal(c.me.map[GY*WW+52], 0, 'world survives restart'); c.ws.close(); b.ws.close();
    console.log('sunucu tamam');
  } finally { await new Promise(r => { srv.once('exit', r); srv.kill(); }); fs.rmSync(dir, { recursive:true, force:true }); }
})().catch(e => { console.error(e); process.exitCode = 1; });
