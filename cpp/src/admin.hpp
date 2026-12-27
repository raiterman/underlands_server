// The admin panel at /admin: sign-in, the page itself and what it may ask for.
// Only a salted hash of the password is kept here (4000 rounds of PBKDF2 over a random 192-bit password).
// ADMIN_USER and ADMIN_HASH replace it, see tools/admin_password.py; ADMIN_HASH=off closes the panel.
#pragma once
#include "json.hpp"
#include "sha256.hpp"
#include "sim.hpp"
#include <functional>
#include <map>
#include <string>

namespace admin {
inline const char* const HASH = "884aafcb56a029209a2e1cdcc1463deb:e52cffcd759159db1fad4b7d333e6df36be91a3cd16c442172b59165ad0ed4d7";
inline std::string hmacRaw(const std::string& k, const std::string& m) { const std::string h = sha::hmac(k, m); std::string r; for (size_t i = 0; i < h.size(); i += 2) r += char(std::stoi(h.substr(i, 2), nullptr, 16)); return r; }
inline std::string slowHash(const std::string& pass, const std::string& salt) { std::string u = hmacRaw(pass, salt+std::string("\0\0\0\1", 4)), r = u; for (int i = 1; i < 4000; i++) { u = hmacRaw(pass, u); for (size_t k = 0; k < r.size(); k++) r[k] ^= u[k]; } return sha::hex(r); }
inline bool same(const std::string& a, const std::string& b) { if (a.size() != b.size()) return false; int d = 0; for (size_t i = 0; i < a.size(); i++) d |= a[i]^b[i]; return !d; }
struct Answer { const char* code = "200 OK"; std::string body = "{}", cookie = ""; };

class Panel {
  std::string user, salt, hash; sim::Hub& hub; std::map<std::string, double> sessions; struct Tries { int n = 0; double at = 0; }; std::map<std::string, Tries> tries; static constexpr double STAY = 12*36e5, WAIT = 3e5;
  static Answer bad(const char* code, const std::string& why) { return {code, J::obj({{"error",why}}).str()}; }
 public:
  Panel(std::string u, const std::string& h, sim::Hub& b) : user(std::move(u)), hub(b) { const size_t c = h.find(':'); if (c != std::string::npos && h.size() == c+65) { salt = h.substr(0, c); hash = h.substr(c+1); } }
  bool on() const { return !hash.empty() && !user.empty(); }
  // ip only counts wrong passwords; https = the player's side of the proxy is encrypted
  Answer ask(const std::string& what, const J& m, const std::string& cookie, const std::string& ip, bool https, double now, const std::function<void()>& store) {
    std::erase_if(sessions, [&](auto& s) { return s.second < now; }); std::erase_if(tries, [&](auto& t) { return now-t.second.at > WAIT; });
    if (what == "login") { if (tries.size() > 5000) return bad("429 Too Many Requests", "Çok fazla deneme, biraz bekle"); auto& t = tries[ip]; if (t.n >= 5) return bad("429 Too Many Requests", "Çok fazla yanlış deneme, 5 dakika bekle"); t.n++; t.at = now;
      const std::string& p = m["pass"].s; const bool ok = p.size() <= 200 && same(slowHash(p, salt), hash); if (!ok || !same(m["user"].s, user)) return bad("403 Forbidden", "Kullanıcı adı veya parola yanlış"); tries.erase(ip);
      const std::string s = sim::newToken()+sim::newToken(); sessions[s] = now+STAY; return {"200 OK", "{}", "bonkadmin="+s+"; Path=/admin; HttpOnly; SameSite=Strict; Max-Age=43200"+(https ? "; Secure" : "")}; }
    std::string s; if (const size_t p = cookie.find("bonkadmin="); p != std::string::npos) s = cookie.substr(p+10, 64); auto it = sessions.find(s); if (it == sessions.end()) return bad("401 Unauthorized", "Oturum açman gerekiyor"); it->second = now+STAY;
    if (what == "logout") { sessions.erase(it); return {"200 OK", "{}", "bonkadmin=; Path=/admin; HttpOnly; SameSite=Strict; Max-Age=0"}; }
    if (what == "meta") return {"200 OK", hub.adminMeta().str()};
    if (what == "list") return {"200 OK", hub.adminList(m["q"].s, m["show"].s).str()};
    const std::string& key = m["key"].s; if (what == "player") { const J p = hub.adminPlayer(key); return p ? Answer{"200 OK", p.str()} : bad("404 Not Found", "Oyuncu bulunamadı"); }
    std::string why = "Bilinmeyen istek"; if (what == "edit") why = hub.adminEdit(key, m["set"]); else if (what == "gems") why = hub.adminGems(key, m["n"]); else if (what == "pack") why = hub.adminPack(key, m["id"].s);
    if (!why.empty()) return bad("400 Bad Request", why); store(); return {"200 OK", hub.adminPlayer(key).str()}; }
};

inline const char* const PAGE = R"HTML(<!doctype html><html lang="tr"><head><meta charset="utf-8"><meta name="viewport" content="width=device-width,initial-scale=1"><title>Bonk Worlds Yönetim</title><style>
:root{color-scheme:dark;--bg:#0b2230;--panel:#123547;--line:#2b5b72;--ink:#eef8fd;--dim:#9cc3d5;--gold:#ffd24a;--good:#7be06a;--bad:#ff8d85}
*{box-sizing:border-box}body{margin:0;background:var(--bg);color:var(--ink);font:15px/1.45 system-ui,sans-serif}[hidden]{display:none!important}
button,input,select{font:inherit;color:inherit}input,select{background:#0a1d29;border:1px solid var(--line);border-radius:6px;padding:8px 10px;min-width:0;width:100%}button{background:#24607c;border:1px solid #4d93b3;border-radius:6px;padding:8px 14px;cursor:pointer;white-space:nowrap}button:hover{background:#2f7596}button.go{background:#2f7d2c;border-color:#66bd5c}button.go:hover{background:#3a9636}button.plain{background:none;border-color:var(--line)}button:disabled{opacity:.5;cursor:default}
:focus-visible{outline:2px solid var(--gold);outline-offset:2px}h1{font-size:18px;margin:0;color:var(--gold)}h2{font-size:18px;margin:0;overflow-wrap:anywhere}h3{font-size:14px;margin:22px 0 8px;color:var(--gold)}label{display:block;color:var(--dim);font-size:13px}label>input,label>select{margin-top:4px;color:var(--ink);font-size:15px}
#login{min-height:100vh;display:grid;place-items:center;padding:16px}#login form{width:min(340px,100%);background:var(--panel);border:1px solid var(--line);border-radius:10px;padding:24px;display:grid;gap:14px}
header{display:flex;gap:12px 20px;align-items:center;flex-wrap:wrap;padding:12px 20px;border-bottom:1px solid var(--line);background:var(--panel)}header .grow{flex:1}main{display:grid;grid-template-columns:minmax(0,1fr) 420px;gap:20px;padding:20px;align-items:start}
.bar{display:flex;gap:10px;margin-bottom:12px}.bar select{width:170px;flex:none}.wrap{overflow-x:auto;border:1px solid var(--line);border-radius:8px}table{border-collapse:collapse;width:100%;font-variant-numeric:tabular-nums}th{text-align:left;font-weight:500;color:var(--dim);font-size:13px}th,td{padding:9px 12px;border-bottom:1px solid #1d465a;white-space:nowrap}tr:last-child td{border-bottom:0}td.n,th.n{text-align:right}tbody tr:hover,tr.on{background:#17455c}td button.name{background:none;border:0;padding:0;font-weight:600;text-align:left;max-width:200px;overflow:hidden;text-overflow:ellipsis}
.dot{display:inline-block;width:9px;height:9px;border-radius:50%;background:#58707c;margin-right:7px}.dot.live{background:var(--good)}.mod{color:#7fe8ff;font-size:13px;margin-left:6px}
aside{background:var(--panel);border:1px solid var(--line);border-radius:8px;padding:18px;position:sticky;top:20px;max-height:calc(100vh - 40px);overflow:auto}.two{display:grid;grid-template-columns:1fr 1fr;gap:10px}.row{display:flex;gap:8px;align-items:end}.row>*:first-child{flex:1;min-width:0}.dim{color:var(--dim);font-size:13px}.check{display:flex;gap:8px;align-items:center;color:var(--ink);font-size:15px;margin-top:12px}.check input{width:18px;height:18px}
#items{display:grid;gap:6px}#items>div{display:grid;grid-template-columns:minmax(0,1fr) 84px 76px;gap:8px;align-items:center}#items .check{margin:0;font-size:13px}#items .check input{width:16px;height:16px}#log{margin:0;padding:0;list-style:none;font-size:13px}#log li{padding:5px 0;border-bottom:1px solid #1d465a;overflow-wrap:anywhere}
#say{position:fixed;left:50%;bottom:20px;transform:translateX(-50%);background:#06151e;border:1px solid var(--line);border-radius:8px;padding:10px 18px;max-width:90vw}#say.err{border-color:var(--bad);color:var(--bad)}.err{color:var(--bad)}
@media(max-width:980px){main{grid-template-columns:minmax(0,1fr);padding:12px}aside{position:static;max-height:none}main.open #left{display:none}}
</style></head><body>
<div id="login" hidden><form><h1>Bonk Worlds Yönetim</h1><label>Kullanıcı adı<input name="user" autocomplete="username" autocapitalize="none" required></label><label>Parola<input name="pass" type="password" autocomplete="current-password" required></label><div class="err" role="alert" id="why"></div><button class="go">Giriş yap</button></form></div>
<div id="app" hidden><header><h1>Bonk Worlds Yönetim</h1><span id="count" class="dim"></span><span class="grow"></span><button class="plain" id="out">Çıkış yap</button></header><main id="main">
<div id="left"><div class="bar"><input id="q" type="search" placeholder="İsim, dünya veya Steam ID ara" aria-label="Oyuncu ara"><select id="show" aria-label="Göster"><option value="">Tüm oyuncular</option><option value="on">Aktif olanlar</option><option value="mod">Moderatörler</option></select></div><div class="wrap"><table><thead><tr><th>Oyuncu</th><th>Durum</th><th class="n">Seviye</th><th class="n">XP</th><th class="n">Gem</th></tr></thead><tbody id="rows"></tbody></table></div><p class="dim" id="more"></p><h3>Son işlemler</h3><ul id="log"></ul></div>
<aside id="side"><p class="dim" id="none">Düzenlemek için listeden bir oyuncu seç.</p><div id="card" hidden><div class="row"><h2 id="name"></h2><button class="plain" id="shut">Kapat</button></div><p class="dim" id="about"></p>
<h3>Gem yolla</h3><form class="row" id="gems"><label>Miktar<input id="gemN" type="number" min="1" max="100000000" required></label><button class="go">Yolla</button></form>
<h3>Paket ver</h3><form class="row" id="pack"><label>Satın almış gibi teslim edilir, gem veya para düşmez<select id="packId"></select></label><button class="go">Paketi ver</button></form>
<form id="edit"><h3>Bilgiler</h3><label>Sabit isim (boşsa Steam veya Guest adı)<input id="nick" maxlength="20"></label><div class="two" style="margin-top:10px"><label>Seviye<input id="lv" type="number" min="1" max="1000" required></label><label>XP <span id="need"></span><input id="xp" type="number" min="0" required></label><label>Gem<input id="g" type="number" min="0" max="2000000000" required></label><label>Susturma (dakika)<input id="mute" type="number" min="0" max="525600" required></label></div><label class="check"><input type="checkbox" id="mod"> Moderatör (atar, susturur, her dünyada kırar, /invis, /noclip)</label>
<h3>Eşyalar</h3><div id="items"></div><div class="row" style="margin-top:10px"><label>Eşya ekle<select id="add"></select></label><button type="button" id="addGo">Ekle</button></div><p><button class="go" id="save">Değişiklikleri kaydet</button></p></form>
<h3>Dünyaları</h3><p class="dim" id="worlds"></p><h3>Steam ödemeleri</h3><p class="dim" id="orders"></p></div></aside></main></div><div id="say" role="status" hidden></div>
<script>
const $=i=>document.getElementById(i),el=(t,c,s)=>{const e=document.createElement(t);if(c)e.className=c;if(s!=null)e.textContent=s;return e},num=n=>Number(n).toLocaleString('tr-TR');let meta=null,cur=null,timer=0,hush=0,seq=0;
const say=(s,err)=>{$('say').textContent=s;$('say').className=err?'err':'';$('say').hidden=false;clearTimeout(hush);hush=setTimeout(()=>$('say').hidden=true,3500)};
async function ask(w,b={}){let r;try{r=await fetch('/admin/api/'+w,{method:'POST',headers:{'Content-Type':'application/json'},body:JSON.stringify(b)})}catch{throw Error('Sunucuya ulaşılamadı')}const j=await r.json().catch(()=>({}));if(r.status==401){gate();throw Error('')}if(!r.ok)throw Error(j.error||'İşlem yapılamadı');return j}
const gate=()=>{clearInterval(timer);$('app').hidden=true;$('login').hidden=false;$('login').querySelector('input').focus()};
const ago=t=>{if(!t)return 'hiç girmedi';const m=Math.max(0,Math.round((Date.now()-t)/6e4));return m<1?'az önce':m<60?m+' dk önce':m<1440?Math.floor(m/60)+' saat önce':Math.floor(m/1440)+' gün önce'};
const state=p=>p.on?(p.world?'Aktif: '+p.world:'Aktif: dünya seçiyor'):'Çevrimdışı, '+ago(p.seen);
async function list(){const n=++seq,d=await ask('list',{q:$('q').value,show:$('show').value});if(n!=seq)return;$('count').textContent=num(d.online)+' aktif, '+num(d.total)+' kayıtlı oyuncu';const had=document.activeElement?.dataset?.key;$('rows').replaceChildren(...d.list.map(p=>{const r=el('tr',cur&&cur.key==p.key?'on':''),a=el('td'),b=el('button','name',p.name);b.dataset.key=p.key;b.onclick=()=>open(p.key);a.append(b);if(p.mod)a.append(el('span','mod','Moderatör'));const s=el('td');s.append(el('span','dot'+(p.on?' live':'')),state(p));r.append(a,s,el('td','n',p.lv),el('td','n',num(p.xp)+' / '+num(p.need)),el('td','n',num(p.gems)));return r}));if(had)document.querySelector('[data-key="'+had+'"]')?.focus();
$('more').textContent=d.found>d.list.length?'İlk '+d.list.length+' oyuncu gösteriliyor, toplam '+num(d.found)+'. Aramayı daralt.':d.found?'':'Eşleşen oyuncu yok.';$('log').replaceChildren(...(d.log.length?d.log.map(l=>el('li','',new Date(l.at).toLocaleString('tr-TR')+'  '+l.s)):[el('li','dim','Henüz işlem yok.')]))}
function itemRow(id,n,worn){const i=meta.items.find(x=>x.id==id);if(!i||document.querySelector('#items [data-id="'+id+'"]'))return;const d=el('div');d.dataset.id=id;const c=el('input');c.type='number';c.min=0;c.max=200;c.value=n;c.dataset.was=n;c.setAttribute('aria-label',i.name+' adedi');d.append(el('span','',i.name),c);if(i.wear){const l=el('label','check'),w=el('input');w.type='checkbox';w.checked=worn;w.dataset.was=worn?1:0;l.append(w,'Giyili');d.append(l)}$('items').append(d);return c}
function show(p){cur=p;$('main').classList.add('open');$('none').hidden=true;$('card').hidden=false;$('name').textContent=p.name;$('about').textContent=state(p)+(p.steam?'. Steam ID: '+p.steam:'. Misafir hesap');$('nick').value=p.nick;$('lv').value=p.lv;$('xp').value=p.xp;$('need').textContent='('+num(p.need)+' olunca seviye atlar)';$('g').value=p.gems;$('mute').value=p.mute;$('mod').checked=p.mod;$('items').replaceChildren();const worn=Object.values(p.worn);for(const [id,n] of Object.entries(p.inv))itemRow(+id,n,worn.includes(+id));$('worlds').textContent=p.worlds.length?p.worlds.join(', '):'Kilitli dünyası yok.';$('orders').textContent=p.orders.length?p.orders.map(o=>num(o.gems)+' gem, $'+(o.cents/100).toFixed(2)+', '+new Date(o.at).toLocaleDateString('tr-TR')).join('; '):'Ödeme yok.'}
const open=async k=>{try{show(await ask('player',{key:k}));list()}catch(e){e.message&&say(e.message,1)}};
const act=(f,w,b,ok)=>$(f).onsubmit=async e=>{e.preventDefault();const t=e.target.querySelector('button.go');t.disabled=true;try{show(await ask(w,{key:cur.key,...b()}));say(ok());await list()}catch(e){e.message&&say(e.message,1)}finally{t.disabled=false}};
let sent=0;act('gems','gems',()=>({n:sent=+$('gemN').value}),()=>{$('gemN').value='';return num(sent)+' gem yollandı'});act('pack','pack',()=>({id:$('packId').value}),()=>'Paket teslim edildi');
act('edit','edit',()=>{const s={},put=(k,v,w)=>{if(v!==w)s[k]=v};put('nick',$('nick').value.trim(),cur.nick);put('lv',+$('lv').value,cur.lv);put('xp',+$('xp').value,cur.xp);put('gems',+$('g').value,cur.gems);put('mute',+$('mute').value,cur.mute);put('mod',$('mod').checked,cur.mod);const inv={},worn={};for(const d of $('items').children){const [n,w]=d.querySelectorAll('input');if(n.value!==n.dataset.was)inv[d.dataset.id]=+n.value;if(w&&+w.checked!=w.dataset.was)worn[d.dataset.id]=w.checked}if(Object.keys(inv).length)s.inv=inv;if(Object.keys(worn).length)s.worn=worn;return{set:s}},()=>'Kaydedildi');
$('addGo').onclick=()=>{const id=+$('add').value,c=itemRow(id,0,false)||document.querySelector('#items [data-id="'+id+'"] input');if(c.value==0)c.value=1;c.focus();c.select()};
$('shut').onclick=()=>{cur=null;$('card').hidden=true;$('none').hidden=false;$('main').classList.remove('open');list().catch(()=>{})};$('out').onclick=async()=>{try{await ask('logout')}catch{}cur=null;$('card').hidden=true;$('none').hidden=false;gate()};
let wait=0;$('q').oninput=()=>{clearTimeout(wait);wait=setTimeout(()=>list().catch(()=>{}),200)};$('show').onchange=()=>list().catch(()=>{});
async function start(){meta=await ask('meta');$('packId').replaceChildren(...meta.packs.map(p=>{const o=el('option','',p.name);o.value=p.id;return o}));$('add').replaceChildren(...meta.items.map(p=>{const o=el('option','',p.name);o.value=p.id;return o}));$('login').hidden=true;$('app').hidden=false;await list();clearInterval(timer);timer=setInterval(()=>document.hidden||list().catch(e=>e.message&&say(e.message,1)),5000)}
document.querySelector('#login form').onsubmit=async e=>{e.preventDefault();const f=e.target;$('why').textContent='';try{await ask('login',{user:f.user.value,pass:f.pass.value});f.pass.value='';await start()}catch(x){$('why').textContent=x.message}};
start().catch(e=>{if(e.message){gate();$('why').textContent=e.message}});
</script></body></html>)HTML";
}
