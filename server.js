// Online server, no dependencies:  node server.js
// PORT (default 8123) and HOST (default 127.0.0.1; use 0.0.0.0 to let other devices in).
const http = require('http'), fs = require('fs'), path = require('path'), crypto = require('crypto');
const { Hub } = require('./src/sim.js');
const PORT = +process.env.PORT || 8123, HOST = process.env.HOST || '127.0.0.1', FILE = process.env.DATA || path.join(__dirname, 'data', 'world.json');
const PAGES = { '/':'index.html', '/index.html':'index.html', '/rig.html':'rig.html' };
const server = http.createServer((q, r) => {
  const f = PAGES[q.url.split('?')[0]]; if (!f) { r.writeHead(404); return r.end(); }
  fs.readFile(path.join(__dirname, f), (e, b) => { r.writeHead(e ? 500 : 200, { 'Content-Type':'text/html; charset=utf-8', 'Cache-Control':'no-cache' }); r.end(b); });
});

let save = null;
try { save = JSON.parse(fs.readFileSync(FILE, 'utf8')); }
catch (e) { if (e.code !== 'ENOENT') { console.error('Kayıt okunamadı, sunucu başlatılmadı:', FILE, e.message); process.exit(1); } }
const socks = new Map();
const world = new Hub((id, m) => socks.get(id)?.send(m), save);
function store() { if (!world.dirty) return; world.dirty = false; fs.mkdirSync(path.dirname(FILE), { recursive:true }); fs.writeFileSync(FILE+'.tmp', JSON.stringify(world)); fs.renameSync(FILE+'.tmp', FILE); }
setInterval(() => world.tick(), 66); setInterval(store, 5000);
for (const s of ['SIGINT','SIGTERM']) process.on(s, () => { store(); process.exit(0); });

function frame(op, data) {
  const n = data.length, h = n < 126 ? Buffer.from([128|op, n]) : n < 65536 ? Buffer.from([128|op, 126, n>>8, n&255]) : Buffer.alloc(10);
  if (n >= 65536) { h[0] = 128|op; h[1] = 127; h.writeBigUInt64BE(BigInt(n), 2); }
  return Buffer.concat([h, data]);
}
let next = 1;
server.on('upgrade', (q, sock) => {
  sock.on('error', () => {});
  let same = false; try { same = new URL(q.headers.origin).host === q.headers.host; } catch {}
  const key = q.headers['sec-websocket-key'];
  if (!same || !key || q.url !== '/ws' || socks.size >= 60) return sock.end('HTTP/1.1 403 Forbidden\r\n\r\n');
  sock.write('HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: ' + crypto.createHash('sha1').update(key+'258EAFA5-E914-47DA-95CA-C5AB0DC85B11').digest('base64') + '\r\n\r\n');
  sock.setNoDelay(true);
  const id = next++; let buf = Buffer.alloc(0), alive = true, budget = 80, last = Date.now();
  const close = () => { clearInterval(beat); if (socks.delete(id)) world.leave(id); sock.destroy(); };
  socks.set(id, { send(m) { if (sock.writableLength > 1e6) return close(); if (!sock.destroyed) sock.write(frame(1, Buffer.from(JSON.stringify(m)))); } });
  const beat = setInterval(() => { if (!alive) return close(); alive = false; sock.write(frame(9, Buffer.alloc(0))); }, 20000);
  sock.on('close', close);
  sock.on('data', d => {
    buf = Buffer.concat([buf, d]);
    while (buf.length >= 2) {
      const op = buf[0]&15, fin = buf[0]&128, masked = buf[1]&128; let n = buf[1]&127, o = 2;
      if (n === 126) { if (buf.length < 4) return; n = buf.readUInt16BE(2); o = 4; }
      if (n === 127 || n > 4096 || !masked || !fin) return close();       // clients only ever send short, whole frames
      if (buf.length < o+4+n) return;
      const mask = buf.subarray(o, o+4), body = Buffer.from(buf.subarray(o+4, o+4+n)); buf = buf.subarray(o+4+n);
      for (let i = 0; i < n; i++) body[i] ^= mask[i&3];
      alive = true;
      if (op === 8) return close();
      if (op === 9) { sock.write(frame(10, body)); continue; }
      if (op !== 1) continue;
      const t = Date.now(); budget = Math.min(80, budget+(t-last)*.06); last = t; if (--budget < 0) return close();
      let m; try { m = JSON.parse(body); } catch { return close(); }
      if (!m || typeof m !== 'object') return close();
      world.handle(id, m);
    }
  });
});
server.listen(PORT, HOST, () => console.log(`Oyun hazır: http://${HOST === '0.0.0.0' ? 'localhost' : HOST}:${PORT}`));
