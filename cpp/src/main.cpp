// Underlands, the SDL2 game client.
//   underlands [--server host:port] [--offline]
// Joins the server when there is one, otherwise plays by the same rules on this machine.
#include "gfx.hpp"
#include "net.hpp"
#include "rig.hpp"
#include "sim.hpp"
#include <ctime>
#include <memory>
using namespace sim;
using std::string;

// ---------- state ----------
struct Say { string s; double t = 0; };
struct Entity { double x = 0, y = 0, tx = 0, ty = 0, vx = 0, vy = 0, t = 0, at = 0, aim = 0, squash = 0, tw = 0; bool ground = true, face = false; string act, name, flag = "tr"; int seq = 0; std::map<string,int> wear; Say say; int worn(const char* k) const { auto i = wear.find(k); return i == wear.end() ? 0 : i->second; } };
struct Me : Entity { int id = 0, hp = 4; double cool = 0, heal = 4, safe = 0, dying = 0, air = 0, want = 0; bool dbl = false, up = false, jumped = false; } pl;
struct CTree { int k, n; double end, total; }; struct CDrop { int id, item, n; double x, y, vy, cy, t; }; struct Crack { int n, hp; double t; };
struct Bit { double x, y, vx, vy, t; unsigned c; int s; }; struct Spark { double x, y, vx, vy, t, l; int z; }; struct Fly { CDrop d; int who; double t; }; struct Float { string s; double x, y, t; };
struct Log { string who, s, time; bool me; double age; };

static Gfx G; static Sound snd; static SDL_Window* win; static SDL_Texture *low, *glow; static int VW, VH;    // VW, VH: window in real pixels
static Map tiles(WW*WH), walls(WW*WH); static string worldName, owner, goWorld, prefs; static bool mine = false, ready = false, greeted = false, bones = false, quitting = false;
static std::map<int, CTree> trees; static std::map<int, CDrop> drops; static std::map<int, Crack> dmg; static std::map<int, double> pop; static std::map<int, Entity> others;
static std::map<int,int> inv; static std::vector<int> order; static int gems = 0; static double gemPop = 0;
static std::vector<Bit> bits; static std::vector<Spark> sparks; static std::vector<Fly> fly; static std::vector<Float> floats; static std::vector<Log> logs; static std::vector<J> lobby;
static enum { FIST, WRENCH, ITEM } tool = FIST; static int held = 0; static J conf = J::obj();
static string toastS, bannerS, namedS; static double toastT = 0, bannerT = 0, namedT = 0;

static int at(int x, int y) { return x<0||x>=WW||y>=WH ? BEDROCK : y<0 ? 0 : tiles[y*WW+x]; }
// Dynamic item & shop catalog received from the server (falls back to compiled sim::ITEMS/SHOP offline)
struct CItem { int id = 0, hp = 0, grow = 0, gem = 0, rare = 0, power = 1; unsigned c[3] = {0,0,0}; string name, img, info, wear; bool bg = false, lock = false, decor = false, glow = false; };
struct COffer { string id, cat, title, info; int price = 0, item = 0, count = 0, seeds = 0, rareItem = 0; double rareChance = 0; bool gold = false; };
static std::vector<CItem> catItems; static std::map<int, const CItem*> catMap; static std::vector<COffer> catShop;
static const CItem* citem(int k) { auto i = catMap.find(k); return i == catMap.end() ? nullptr : i->second; }
static bool hasItemId(int k) { return citem(k) != nullptr || item(k) != nullptr; }
static string itemBaseName(int k) { if (auto* c = citem(k)) return c->name; if (auto* i = item(k)) return i->name; return "?"; }
static string itemImg(int k) { if (auto* c = citem(k)) return c->img; if (auto* i = item(k); i && i->img) return i->img; return ""; }
static string itemInfo(int k) { if (auto* c = citem(k)) return c->info; if (auto* i = item(k); i && i->info) return i->info; return ""; }
static string itemWear(int k) { if (auto* c = citem(k)) return c->wear; if (auto* i = item(k); i && i->wear) return i->wear; return ""; }
static int itemHp(int k) { if (auto* c = citem(k)) return c->hp; if (auto* i = item(k)) return i->hp; return 0; }
static int itemGrow(int k) { if (auto* c = citem(k)) return c->grow; if (auto* i = item(k)) return i->grow; return 0; }
static int itemGem(int k) { if (auto* c = citem(k)) return c->gem; if (auto* i = item(k)) return i->gem; return 0; }
static int itemRare(int k) { if (auto* c = citem(k)) return c->rare; if (auto* i = item(k)) return i->rare; return 0; }
static bool itemBg(int k) { if (auto* c = citem(k)) return c->bg; if (auto* i = item(k)) return i->bg; return false; }
static bool itemLock(int k) { if (auto* c = citem(k)) return c->lock; if (auto* i = item(k)) return i->lock; return false; }
static bool itemDecor(int k) { if (auto* c = citem(k)) return c->decor; return isDecorBlock(k); }
static bool itemGlow(int k) { if (auto* c = citem(k)) return c->glow; return k == LAMP || k == LAVA || k == XMAS_BLOCK || k == NEON_BLK || k == CHANDELIER; }
static unsigned itemCol(int k, int i) { if (auto* c = citem(k)) return c->c[i]; if (auto* it = item(k)) return it->c[i]; return 0; }
static bool clientIsItem(int n) { int b = isSeed(n) ? n-SEED : n; if (!hasItemId(b)) return false; if (n > GEAR) return !itemWear(b).empty(); if (n > SEED) return itemGrow(b) > 0; return itemGrow(b) > 0 || itemLock(b) || b == ATM || itemDecor(b); }
static void loadCatalog(const J& m) {
  catItems.clear(); catMap.clear(); catShop.clear();
  for (auto& q : m["items"].a) {
    CItem c; c.id = q["id"].i(); c.name = q["name"].s; c.img = q["img"].s; c.hp = q["hp"].i(); c.grow = q["grow"].i(); c.gem = q["gem"].i();
    c.info = q["info"].s; c.bg = q["bg"].yes(); c.lock = q["lock"].yes(); c.wear = q["wear"].s; c.rare = q["rare"].i();
    c.decor = q["decor"].yes(); c.glow = q["glow"].yes(); c.power = q["power"].i(1);
    for (int i = 0; i < 3 && i < int(q["c"].a.size()); i++) c.c[i] = unsigned(q["c"].a[i].num());
    catItems.push_back(std::move(c));
  }
  for (auto& c : catItems) catMap[c.id] = &c;
  for (auto& q : m["shop"].a) {
    COffer o; o.id = q["id"].s; o.cat = q["cat"].s; o.price = q["price"].i(); o.item = q["item"].i(); o.count = q["count"].i();
    o.seeds = q["seeds"].i(); o.rareItem = q["rareItem"].i(); o.rareChance = q["rareChance"].num();
    o.title = q["title"].s; o.info = q["info"].s; o.gold = q["gold"].yes();
    catShop.push_back(std::move(o));
  }
}
static string itemName(int n) { return n == GEM ? "gem" : isSeed(n) ? itemBaseName(n-SEED)+" tohumu" : itemBaseName(n); }
static string clockS(int s) { char b[16]; if (s >= 3600) snprintf(b, 16, "%d:%02d:%02d", s/3600, s/60%60, s%60); else snprintf(b, 16, "%d:%02d", s/60, s%60); return b; }
static double secs() { return SDL_GetTicks64()/1000.; }
static void toast(const string& s) { toastS = s; toastT = 2.2; }
static void saveConf() { writeFile(prefs+"settings.json", conf.str()); }
static void sfx(const char* n, int key = -1, double k = 0) { if (key >= 0 && std::hypot(key%WW*T-pl.x, key/WW*T-pl.y) > 420) return; snd.play(n, k); }
static void logLine(const string& s, const string& who = "", bool me = false) { time_t t = time(nullptr); char b[8]; strftime(b, 8, "%H:%M", localtime(&t)); logs.push_back({who, s, b, me, 0}); if (logs.size() > 60) logs.erase(logs.begin()); }

// ---------- connection ----------
static net::Client ws; static std::unique_ptr<Hub> local; static std::vector<J> inbox; static string host = "underlands.octotech.az", port = "443"; static bool useTls = true; static bool everOnline = false, wasOpen = false; static int retry = 0; static double retryAt = 0, hubTick = 0, hubSave = 0;
static void recvMsg(const J& m);
static void flushLocal() { while (!inbox.empty()) { auto q = std::move(inbox); inbox.clear(); for (auto& m : q) recvMsg(m); } }
static void send(const J& m) { if (local) { local->handle(1, m); flushLocal(); } else ws.send(m.str()); }
static void goOffline() { J s; string t; if (readFile(prefs+"world.json", t) && !J::parse(t, s)) { rename((prefs+"world.json").c_str(), (prefs+"world.bozuk.json").c_str()); s = J(); toast("Kayıt okunamadı, yedeği saklandı"); }
  local = std::make_unique<Hub>(Env{[](int, const J& m) { inbox.push_back(m); }, nowMs, rnd}, s); send(J::obj({{"t","hi"}, {"token",conf["offtoken"].s}, {"flag",pl.flag}})); }
static void saveLocal() { if (local && local->dirty() && writeFile(prefs+"world.json", local->save().str())) local->saved(); }
static void netTick() {
  if (local) { double n = nowMs(); if (n-hubTick >= 66) { hubTick = n; local->tick(); flushLocal(); } if (n-hubSave > 4000) { hubSave = n; saveLocal(); } return; }
  ws.poll([](const string& s) { J m; if (J::parse(s, m)) recvMsg(m); });
  if (ws.st == net::Client::Open && !wasOpen) { wasOpen = everOnline = true; retry = 0; send(J::obj({{"t","hi"}, {"token",conf["token"].s}, {"flag",pl.flag}})); if (!goWorld.empty()) send(J::obj({{"t","enter"}, {"w",goWorld}})); }
  if (ws.st == net::Client::Closed) { if (wasOpen) { wasOpen = false; others.clear(); retryAt = secs()+.8; } else if (!everOnline) return goOffline(); else if (retryAt == 0) retryAt = secs()+std::min(8., .8*(1<<std::min(4, ++retry))); if (retryAt && secs() >= retryAt) { retryAt = 0; ws.start(host, port, useTls); } }
}

// ---------- particles ----------
static void burst(int key, int k, int n) { const Item* I = item(k); if (!I || !I->grow) return; for (int i = 0; i < n; i++) bits.push_back({key%WW*T+rnd()*T, key/WW*T+rnd()*T, rnd()*150-75, -rnd()*160, .4+rnd()*.3, I->c[i%3], 1+i%3}); }
static void stars(double x, double y, int n) { for (int i = 0; i < n; i++) { double a = rnd()*6.28, v = 35+rnd()*95; sparks.push_back({x+cos(a)*5, y+sin(a)*5, cos(a)*v, sin(a)*v-45, 0, .45+rnd()*.45, rnd() < .5 ? 0 : 1}); } }
static void dust(int n) { for (int i = 0; i < n*2; i++) bits.push_back({pl.x+(i%2 ? 5 : -5), pl.y-1, (i%2 ? 1 : -1)*(15+rnd()*45), -rnd()*55, .18+rnd()*.15, i%3 ? 0xd8c8a8u : 0xa89878u, 1+i%2}); }

// ---------- messages from the server ----------
static Entity* who(int id) { if (id == pl.id) return &pl; auto i = others.find(id); return i == others.end() ? nullptr : &i->second; }
static bool goldHand(const J& m) { Entity* e = m["by"] ? who(m["by"].i()) : nullptr; return e && e->worn("hand"); }
static std::map<string,int> wearOf(const J& j) { std::map<string,int> r; for (auto& [k, v] : j.o) if (v.i() > GEAR && isItem(v.i())) r[k] = v.i(); return r; }
static Entity entity(const J& p) { Entity e; auto& s = p["s"].a; if (s.size() == 9) { e.x = e.tx = s[0].num(); e.y = e.ty = s[1].num(); e.face = s[4].yes(); e.seq = s[8].i(); } e.name = p["name"].s; e.flag = p["flag"].s; e.wear = wearOf(p["wear"]); return e; }
static std::map<int, double> atms;
static void setAtm(const J& m) { int key = m["key"].i(-1); if (key < 0 || key >= WW*WH) return; double rem = m["rem"].num(-1); if (rem < 0) atms.erase(key); else atms[key] = secs()+rem/1000.; }
static void setTree(const J& m) { int key = m["key"].i(), k = m["k"].i(); if (k && item(k) && item(k)->grow) trees[key] = {k, std::clamp(m["n"].i(), 2, 5), secs()+m["rem"].num()/1000, std::max(1., m["total"].num()/1000)}; else trees.erase(key); }
static void setDrop(const J& d, bool settled = false) { int id = d["id"].i(), it = d["item"].t == J::Str ? GEM : d["item"].i(); if (it != GEM && !isItem(it)) return; auto o = drops.find(id); double cy = settled ? d["y"].num() : o != drops.end() ? o->second.cy : d["from"].num(), t = o != drops.end() ? o->second.t : 0; drops[id] = {id, it, d["n"].i(1), d["x"].num(), d["y"].num(), 0, cy, t}; }
static double camX = 0, camY = 0; static int W = 1, H = 1; static bool centerCam = false; static string sentS; static double sendT = 0;
static void readInv(const J& m) { inv.clear(); for (auto& [k, v] : m["inv"].o) if (clientIsItem(atoi(k.c_str())) && v.i() > 0) inv[atoi(k.c_str())] = v.i(); gems = m["gems"].i(); for (int& n : order) if (!inv.count(n)) n = 0; for (auto& [k, n] : inv) if (std::find(order.begin(), order.end(), k) == order.end()) { auto z = std::find(order.begin(), order.end(), 0); if (z == order.end()) order.push_back(k); else *z = k; } if (tool == ITEM && !inv.count(held)) tool = FIST; }
static bool solidBox(double x, double y); static void openChat(bool v); static void showLobby(); static void bought();
static void recvMsg(const J& m) {
  const string& t = m["t"].s; int key = m["key"].i(-1); bool k = key >= 0 && key < WW*WH;
  if (t == "hello") { pl.name = m["name"].s; conf.set(local ? "offtoken" : "token", m["token"].s); saveConf(); }
  else if (t == "catalog") { loadCatalog(m); }
  else if (t == "lobby") { if (!goWorld.empty()) return; ready = false; others.clear(); lobby = m["l"].a; showLobby(); }
  else if (t == "welcome") {
    auto grab = [](const J& a, Map& o) { for (size_t i = 0; i < o.size() && i < a.a.size(); i++) { int v = a.a[i].i(); o[i] = v > 0 && v < SEED && hasItemId(v) ? v : 0; } }; grab(m["map"], tiles); grab(m["bg"], walls);
    if (worldName != m["world"].s) greeted = ready = false; worldName = goWorld = m["world"].s; owner = m["owner"].s; mine = m["mine"].yes(); conf.set("lastw", worldName); saveConf();
    trees.clear(); for (auto& q : m["trees"].a) setTree(q); atms.clear(); for (auto& q : m["atms"].a) setAtm(q); drops.clear(); for (auto& d : m["drops"].a) setDrop(d, true); dmg.clear(); others.clear(); for (auto& p : m["players"].a) others[p["id"].i()] = entity(p); pl.name = m["name"].s; pl.id = m["id"].i(); pl.wear = wearOf(m["wear"]); readInv(m);
    if (!ready || solidBox(pl.x, pl.y)) { pl.x = SPAWN*T+16; pl.y = GY*T; pl.vx = pl.vy = 0; centerCam = true; } ready = true; sentS.clear();
    if (!greeted) { logLine(worldName+" dünyasına girdin."); if (!owner.empty()) logLine(mine ? "Bu dünya senin." : "Bu dünya "+owner+" tarafından kilitli."); bannerS = worldName; bannerT = 2.4; pl.hp = 4; pl.dying = 0; pl.act.clear(); greeted = true; sfx("door"); } }
  else if (t == "owner") { owner = m["name"].s; mine = m["mine"].yes(); logLine(owner.empty() ? worldName+" kilidi kaldırıldı." : worldName+" artık "+owner+" tarafından kilitli."); sfx("door"); }
  else if (t == "wear") { if (Entity* e = who(m["id"].i())) e->wear = wearOf(m["wear"]); }
  else if (t == "bought") { string g; for (auto& [q, n] : m["got"].o) { if (!g.empty()) g += ", "; g += std::to_string(n.i())+" "+itemName(atoi(q.c_str())); } bought(); toast("Aldın: "+g); logLine("Mağazadan aldın: "+g); sfx("buy"); stars(pl.x, pl.y-18, 16); }
  else if (t == "join") { others[m["p"]["id"].i()] = entity(m["p"]); logLine(m["p"]["name"].s+" dünyaya girdi"); sfx("door"); }
  else if (t == "leave") { auto i = others.find(m["id"].i()); if (i != others.end()) { logLine(i->second.name+" ayrıldı"); others.erase(i); } }
  else if (t == "ps") { for (auto& e : m["l"].a) { if (e.a.size() != 2 || e.a[1].a.size() != 9) continue; auto i = others.find(e.a[0].i()); if (i == others.end()) continue; Entity& o = i->second; auto& s = e.a[1].a; o.tx = s[0].num(); o.ty = s[1].num(); o.vx = s[2].num(); o.vy = s[3].num(); o.face = s[4].yes(); o.ground = s[5].yes(); if (s[8].i() != o.seq) { o.seq = s[8].i(); o.act = s[6].s; o.at = o.act == "punch" ? .2 : 0; o.aim = s[7].num(); } } }
  else if (t == "flag") { auto i = others.find(m["id"].i()); if (i != others.end()) i->second.flag = m["flag"].s; }
  else if ((t == "tile" || t == "bg") && k) { int v = m["k"].i(), was = m["was"].i(); if (v && !hasItemId(v)) return; (t == "tile" ? tiles : walls)[key] = v; if (t == "tile" && v != ATM) atms.erase(key); dmg.erase(key); if (was) { burst(key, was, t == "tile" ? 18 : 14); if (goldHand(m)) stars(key%WW*T+16, key/WW*T+16, 12); } else if (t == "tile") pop[key] = .14; sfx(was ? "break" : "place", key); }
  else if (t == "atm" && k) { setAtm(m); }
  else if (t == "xmas" && k) { double wx = key%WW*T+16, wy = key/WW*T+16; if (m["win"].yes()) { stars(wx, wy, 40); burst(key, XMAS_BLOCK, 28); floats.push_back({"YOU WIN! +50.000", wx, wy-16, 2.8}); sfx("buy"); } else { floats.push_back({"No Prize", wx, wy-12, 1.4}); sfx("no"); } }
  else if (t == "dmg" && k) { dmg[key] = {m["n"].i(), std::max(1, m["hp"].i()), 4}; burst(key, m["k"].i(), 5); if (goldHand(m)) stars(key%WW*T+16, key/WW*T+16, 5); sfx("hit", key, m["n"].num()/std::max(1, m["hp"].i())); }
  else if (t == "tree" && k) { setTree(m); dmg.erase(key); if (m["harvest"]) burst(key, m["harvest"].i(), 14); sfx(m["harvest"] ? "break" : "plant", key); }
  else if (t == "drop") setDrop(m["d"]);
  else if (t == "take") { auto i = drops.find(m["d"].i()); if (i == drops.end()) return; CDrop d = i->second; drops.erase(i); if (!m["by"]) return; int id = m["by"].i(); if (who(id)) fly.push_back({d, id, 0}); if (id == pl.id) { sfx(d.item == GEM ? "gem" : "pick"); if (d.item == GEM) gemPop = .22; else floats.push_back({"+"+std::to_string(d.n)+" "+itemName(d.item), d.x, d.y-14, 1.1}); } }
  else if (t == "inv") readInv(m);
  else if (t == "msg") { toast(m["s"].s); sfx("no"); }
  else if (t == "chat") { Entity* o = who(m["id"].i()); if (o) o->say = {m["s"].s, std::min(8., 3.5+m["s"].s.size()*.05)}; logLine(m["s"].s, m["name"].s, o == &pl); sfx("chat"); }
}

// ---------- movement and rules felt by the player ----------
constexpr double HW = 9, HH = 29, RUN = 152, JUMP = 408, GRAV = 1000, FALL = 440;
struct { bool left = false, right = false, up = false, fist = false; void clear() { *this = {}; } } keys, pads;
static bool placing() { return tool == ITEM && held < GEAR; }
static void act(const string& n, double t = 0, double aim = 0) { pl.act = n; pl.at = t; pl.aim = aim; pl.seq++; }
static bool solidBox(double x, double y) { for (int j = fdiv(y-HH); j <= fdiv(y-.01); j++) for (int i = fdiv(x-HW); i <= fdiv(x+HW-.01); i++) if (solid(at(i, j))) return true; return false; }
static void moveBy(double dx, double dy) { int n = std::max(1, int(std::ceil(std::max(std::fabs(dx), std::fabs(dy))))); double sx = dx/n, sy = dy/n; for (int i = 0; i < n; i++) { if (!solidBox(pl.x+sx, pl.y)) pl.x += sx; else { pl.vx = 0; sx = 0; }
  if (!solidBox(pl.x, pl.y+sy)) pl.y += sy; else { if (sy > 0) { pl.y = std::round(pl.y); if (pl.air > .12 && pl.vy > 150) { pl.squash = .09; dust(4); sfx("land"); } pl.ground = true; } pl.vy = 0; sy = 0; } } }
static bool reach(int i, int j) { return std::hypot(i*T+16-pl.x, j*T+16-(pl.y-15)) < T*2.9; }
static void report(bool now) { char b[160]; snprintf(b, 160, "%.1f,%.1f,%.0f,%.0f,%d,%d,%s,%.0f,%d", pl.x, pl.y, pl.vx, pl.vy, pl.face, pl.ground, pl.act.c_str(), pl.aim, pl.seq); if (sentS != b && (now || sendT <= 0)) { sentS = b; sendT = .066; auto r1 = [](double v) { return std::round(v*10)/10; }; send(J::obj({{"t","p"}, {"s",J::list({r1(pl.x), r1(pl.y), std::round(pl.vx), std::round(pl.vy), int(pl.face), int(pl.ground), pl.act, std::round(pl.aim), pl.seq})}})); } }
static void useTile(int i, int j, bool place) {
  if (pl.cool > 0) return; pl.cool = .2; if (at(i, j) == LOCK && !owner.empty()) toast(worldName+" dünyasının sahibi: "+owner);
  double dx = i*T+16-pl.x, dy = j*T+16-(pl.y-14); if (std::fabs(dx) > 8) pl.face = dx > 0; act("punch", .2, std::clamp(-std::atan2(dy, std::max(10., std::fabs(dx)))*180/M_PI, -65., 65.));
  bool inside = i >= 0 && i < WW && j >= 0 && j < WH; int key = j*WW+i; if (place ? !reach(i, j) || at(i, j) : !at(i, j) && !(inside && (walls[key] || trees.count(key)))) sfx("swing"); if (pl.worn("hand")) sfx("star");
  if (reach(i, j)) { report(true); send(place ? J::obj({{"t","use"}, {"i",i}, {"j",j}, {"item",held}}) : J::obj({{"t","hit"}, {"i",i}, {"j",j}})); } }
static void die() { if (pl.dying) return; pl.dying = 1.5; act("death"); sfx("die"); }
static void stepAct(Entity& e, double dt) { e.t += dt; e.squash = std::max(0., e.squash-dt); if (!e.act.empty()) { e.at += dt; auto& a = rig::anim(e.act); if (e.at >= double(a.n)/a.fps+(e.act == "death" ? 1 : 0)) e.act.clear(); } }
static double S = 4; static int goal = 4, base = 0, zMin = 1, zMax = 9;
static struct { int x = 0, y = 0, px = 0, py = 0, wheel = 0; bool down = false, up = false, world = false, inside = true; R owner{}; } mouse;
static std::pair<double, double> toWorld(int x, int y) { return {x/S+camX, y/S+camY}; }
static void step(double dt) {
  bool L = keys.left || pads.left, Rt = keys.right || pads.right, up = keys.up || pads.up, fist = keys.fist || pads.fist; int dir = int(Rt)-int(L); const bool dead = pl.act == "death" || pl.dying; double tv = dead ? 0 : dir*RUN, ac = (pl.ground ? (dir ? 1500 : 1900) : 1150)*dt; pl.vx += std::clamp(tv-pl.vx, -ac, ac); if (std::fabs(pl.vx) < .5) pl.vx = 0; if (dir && !dead) { pl.face = dir > 0; if (pl.act == "wave") pl.act.clear(); }
  // a jump still counts just after leaving a ledge or just before landing; letting go early makes it shorter
  pl.air = pl.ground ? 0 : pl.air+dt; pl.want -= dt; if (up) pl.want = .1;
  if (up && !pl.up && !pl.ground && pl.air >= .09 && !pl.dbl && pl.worn("back") == WINGS && !dead) { pl.vy = -JUMP*.88; pl.dbl = pl.jumped = true; pl.want = 0; sfx("jump"); for (int i = 0; i < 8; i++) bits.push_back({pl.x+rnd()*24-12, pl.y-12, rnd()*80-40, 20+rnd()*60, .4, i%2 ? 0xffffffu : 0xcfe0f0u, 2}); } pl.up = up; if (pl.ground) pl.dbl = false;
  if (pl.want > 0 && pl.air < .09 && !pl.jumped && !dead) { pl.vy = -JUMP; pl.ground = false; pl.jumped = true; pl.want = 0; pl.air = 1; dust(3); sfx("jump"); if (pl.act == "wave") pl.act.clear(); }
  if (!up && pl.vy < -150) pl.vy += 1700*dt; pl.vy = std::min(FALL, pl.vy+GRAV*dt); if (pl.vy >= 0) pl.jumped = false;
  bool was = pl.ground; pl.ground = false; moveBy(pl.vx*dt, pl.vy*dt); if (was && !pl.ground && pl.vy > 0 && pl.vy < 30 && solidBox(pl.x, pl.y+1)) pl.ground = true; pl.cool -= dt; stepAct(pl, dt);
  if (!dead) { if (fist && pl.cool <= 0) useTile(fdiv(pl.x)+(pl.face ? 1 : -1), fdiv(pl.y-15), false); if (mouse.world && tool != WRENCH) { auto [x, y] = toWorld(mouse.x, mouse.y); int i = fdiv(x), j = fdiv(y); if (!placing() || reach(i, j)) useTile(i, j, placing()); } }
  if (pl.dying && (pl.dying -= dt) <= 0) { pl.dying = 0; pl.act.clear(); pl.x = SPAWN*T+16; pl.y = GY*T; pl.vx = pl.vy = 0; pl.hp = 4; sfx("door"); stars(pl.x, pl.y-16, 8); }
  pl.safe -= dt; if ((pl.heal -= dt) <= 0) { pl.heal = 4; pl.hp = std::min(4, pl.hp+1); }
  if (!pl.dying && pl.safe <= 0) { auto La = [](double x, double y) { return at(fdiv(x), fdiv(y)) == LAVA; }; double X = pl.x, Y = pl.y; bool l = La(X-HW-1.5, Y-4) || La(X-HW-1.5, Y-HH+3), r = La(X+HW+1.5, Y-4) || La(X+HW+1.5, Y-HH+3), f = La(X-HW+1, Y+1.5) || La(X+HW-1, Y+1.5), u = La(X, Y-HH-1.5);
    if (l || r || f || u) { pl.safe = .45; pl.heal = 4; pl.vy = u ? 120 : -300; pl.vx = l ? 190 : r ? -190 : pl.vx ? pl.vx : pl.face ? 60 : -60; pl.ground = false; pl.jumped = true; pl.air = 1; sfx("burn"); static const unsigned C[] = {0xffd040,0xf06414,0xa01c08}; for (int i = 0; i < 12; i++) bits.push_back({X+rnd()*16-8, Y-rnd()*20, rnd()*120-60, -60-rnd()*120, .5, C[i%3], 2}); if (--pl.hp <= 0) die(); else act("hurt"); } }
  sendT -= dt; report(false);
  auto sparkle = [&](Entity& e) { if (e.worn("hand") && (e.tw -= dt) <= 0) { e.tw = .25+rnd()*.4; sparks.push_back({e.x+(e.face ? 1 : -1)*(9+rnd()*10), e.y-14-rnd()*13, 0, -9, 0, .55, rnd() < .4 ? 1 : 2}); } if (e.say.t > 0) e.say.t -= dt; }; sparkle(pl);
  for (auto& [id, o] : others) { stepAct(o, dt); sparkle(o); double e = std::hypot(o.tx-o.x, o.ty-o.y) > 120 ? 1 : std::min(1., dt*14); o.x += (o.tx-o.x)*e; o.y += (o.ty-o.y)*e; }
  auto age = [dt](auto& m, auto f) { for (auto i = m.begin(); i != m.end();) if ((f(i->second) -= dt) <= 0) i = m.erase(i); else ++i; }; age(pop, [](double& t) -> double& { return t; }); age(dmg, [](Crack& c) -> double& { return c.t; });
  for (auto& f : floats) { f.t -= dt; f.y -= 22*dt; } std::erase_if(floats, [](auto& f) { return f.t <= 0; }); for (auto& b : bits) { b.t -= dt; b.vy += 500*dt; b.x += b.vx*dt; b.y += b.vy*dt; } std::erase_if(bits, [](auto& b) { return b.t <= 0; });
  for (auto& [id, d] : drops) { d.t += dt; if (d.cy < d.y) { d.vy += 600*dt; d.cy = std::min(d.y, d.cy+d.vy*dt); } else { d.cy = d.y; d.vy = 0; } }
  for (auto& s : sparks) { s.t += dt; s.vy += (s.z < 2 && s.vx ? 190 : 0)*dt; s.x += s.vx*dt; s.y += s.vy*dt; s.vx *= 1-1.5*dt; } std::erase_if(sparks, [](auto& s) { return s.t >= s.l; }); for (auto& f : fly) f.t += dt*5; std::erase_if(fly, [](auto& f) { return f.t >= 1; });
}

// ---------- drawing the world, one art pixel at a time, into a small texture ----------
static void view() { int w = int(std::ceil(VW/S)), h = int(std::ceil(VH/S)); if (w == W && h == H && low) return; double ox = camX+W/2., oy = camY+H*.6; W = w; H = h; if (low) SDL_DestroyTexture(low); low = SDL_CreateTexture(G.r, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_TARGET, W, H); SDL_SetTextureBlendMode(low, SDL_BLENDMODE_NONE); camX = ox-W/2.; camY = oy-H*.6; }
static void setZoom(double z) { goal = std::clamp(int(std::round(z)), zMin, zMax); }
static void resize() { SDL_GetRendererOutputSize(G.r, &VW, &VH); int ww, wh; SDL_GetWindowSize(win, &ww, &wh); G.P = std::max(1, int(std::round(2.*VW/std::max(1, ww)))); double ratio = base ? double(goal)/base : 1; base = std::max(1, int(std::round(std::min(VW/210., VH/232.)))); zMin = std::max({1, int(std::ceil(std::max(double(VW)/(WW*T), double(VH)/(WH*T)))), int(std::round(base*.4))}); zMax = std::max(zMin+3, int(std::round(base*2.5))); setZoom(base*ratio); S = goal; view(); }
static rig::Pose poseNow(const Entity& e) {
  using namespace rig; auto fr = [](const char* n, double t, bool loop = false) -> const Frame& { auto& a = anim(n); int i = std::max(0, int(t*a.fps)); return a.f[loop ? i%a.n : std::min(i, a.n-1)]; }; Pose p{}; auto put = [&](const Frame& f) { static_cast<Frame&>(p) = f; };
  if (!e.act.empty() && e.act != "punch") { put(fr(e.act.c_str(), e.at)); return p; }
  const Frame* J = anim("jump").f; const bool still = e.ground && std::fabs(e.vx) <= 14; if (!e.ground) { put(J[e.vy < -200 ? 4 : e.vy < 90 ? 6 : 9]); p.clear(ROOT); } else if (e.squash > 0) put(J[11]); else put(still ? fr("idle", e.t, true) : fr("run", e.t*1.7, true));
  if (e.act == "punch") { const Frame& q = fr("punch", e.at); if (still) put(q); else { p.copy(ARM_R, q, ARM_R); p.copy(FOREARM_R, q, FOREARM_R); p.mouth = q.mouth; } if (q.r[ARM_R] > 40) p.r[ARM_R] += e.aim;
    // with a tool, the front hand does the work and the wrist chops
    if (e.worn("hand")) { double a = p.r[ARM_R]; p.clear(ARM_L); p.r[ARM_L] = std::max(-40., a); p.copy(FOREARM_L, q, FOREARM_R); p.clear(HAND_L); p.r[HAND_L] = e.at < .3 ? 35 : e.at < .5 ? -60 : 0; if (e.ground) { const Frame& b = still ? fr("idle", e.t, true) : fr("run", e.t*1.7, true); p.copy(ARM_R, b, ARM_R); p.copy(FOREARM_R, b, FOREARM_R); } else { p.clear(ARM_R); p.clear(FOREARM_R); } } }
  return p; }
static rig::Wear wearNow(const Entity& e) { rig::Wear w; if (e.worn("hand")) w.hand = "pickaxe"; int h = e.worn("head"); if (h) w.head = h == CROWN ? "crown" : "cap"; if (e.worn("face")) w.face = "shades"; w.wings = e.worn("back"); int s = e.worn("shirt"); w.shirt = s == 206 ? 1 : s == 207 ? 2 : 0; w.pants = e.worn("pants") ? 3 : 0; w.feet = e.worn("feet") ? 4 : 0; return w; }
constexpr int BW = 80, BH = 72;
static std::vector<rig::M> drawPerson(const Entity& e, int cx, int cy) { static unsigned char buf[BW*BH*4]; memset(buf, 0, sizeof buf); auto p = poseNow(e); p.wear = wearNow(e); if (p.wear.wings) p.flap = e.ground ? sin(e.t*2.2)*5 : sin(e.t*17)*24; auto m = rig::render(p, buf, BW, BH, 40.5, 60, e.face);
  SDL_Texture* t = SDL_CreateTexture(G.r, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, BW, BH); if (!t) return m; SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND); SDL_UpdateTexture(t, nullptr, buf, BW*4); R d{int(std::round(e.x))-cx-40, int(std::round(e.y))-cy-60, BW, BH}; SDL_RenderCopy(G.r, t, nullptr, &d); SDL_RenderFlush(G.r); SDL_DestroyTexture(t); return m; }
// bold pixel letters for name tags
static const char* const* tagGlyph(char c) { static const std::map<char, std::vector<const char*>> F = {
  {'G',{".####","##...","##...","##.##","##.##","##.##",".####"}},{'u',{".....",".....","##.##","##.##","##.##","##.##",".####"}},{'e',{".....",".....",".###.","##.##","#####","##...",".####"}},{'s',{"....","....",".###","##..","####","..##","###."}},{'t',{".##.",".##.","####",".##.",".##.",".##.","..##"}},
  {'0',{".###.","##.##","##.##","##.##","##.##","##.##",".###."}},{'1',{".##","###",".##",".##",".##",".##",".##"}},{'2',{"####.","...##","...##",".###.","##...","##...","#####"}},{'3',{"####.","...##","...##",".###.","...##","...##","####."}},{'4',{"##.##","##.##","##.##","#####","...##","...##","...##"}},
  {'5',{"#####","##...","####.","...##","...##","...##","####."}},{'6',{".###.","##...","##...","####.","##.##","##.##",".###."}},{'7',{"#####","...##","...##","..##.","..##.",".##..",".##.."}},{'8',{".###.","##.##","##.##",".###.","##.##","##.##",".###."}},{'9',{".###.","##.##","##.##",".####","...##","...##",".###."}}}; auto i = F.find(c); return i == F.end() ? nullptr : i->second.data(); }
static int headTop(const Entity& e) { int h = e.worn("head"); return h == CROWN ? 55 : h ? 50 : 47; }
static void drawTag(const Entity& e, int cx, int cy) { int w = 3; for (char c : e.name) if (auto g = tagGlyph(c)) w += int(strlen(g[0]))+1; const R& f = G.get("flag_"+e.flag); int x = int(std::round(e.x))-cx-((w+f.w+2)>>1), y = int(std::round(e.y))-cy-headTop(e); G.draw(f, x, y-1, f.w, f.h); x += f.w+3; y++;
  for (int pass = 0; pass < 2; pass++) { G.col(pass ? 0xffffff : 0); int X = x; for (char c : e.name) if (auto g = tagGlyph(c)) { int n = int(strlen(g[0])); for (int j = 0; j < 7; j++) for (int i = 0; i < n; i++) if (g[j][i] == '#') { R d = pass ? R{X+i, y+j, 1, 1} : R{X+i-1, y+j-1, 3, 4}; SDL_RenderFillRect(G.r, &d); } X += n+1; } } }
// soft blocks join up: which sides (and inner corners) of a tile touch air
static bool isFull(int i, int j) { int k = at(i, j); return solid(k) && k != GLASS && k != LOCK && k != ATM && k != SUGARCANE && k != CHANDELIER; }
static bool isWall(int i, int j) { return isFull(i, j) || i<0 || i>=WW || j>=WH || (j>=0 && walls[j*WW+i]); }
template <class F> static int sides(int i, int j, F f) { bool u = !f(i,j-1), r = !f(i+1,j), d = !f(i,j+1), l = !f(i-1,j); return u|r<<1|d<<2|l<<3|(!u&&!l&&!f(i-1,j-1))<<4|(!u&&!r&&!f(i+1,j-1))<<5|(!d&&!r&&!f(i+1,j+1))<<6|(!d&&!l&&!f(i-1,j+1))<<7; }
static const R& edgeOf(int k, int m, int v) { static std::vector<R> c(SEED*256*3, R{0,0,-1,0}); R& r = c[(k*256+m)*3+v]; if (r.w < 0) { string img = itemImg(k); r = img.empty() ? R{0,0,0,0} : G.get("e_"+img+"_"+std::to_string(m)+"_"+std::to_string(v)); } return r; }
static bool joins(int k) { return k && edgeOf(k, 0, 0).w > 0; }
static R gearFit(const R& s, int box) { double z = std::min(1., double(box)/std::max(s.w, s.h)); return {0, 0, int(std::round(s.w*z)), int(std::round(s.h*z))}; }
static const R& itemSpr(int n) { return n == GEM ? G.get("gem_5") : G.get(n > GEAR ? "gear_"+std::to_string(n) : n > SEED ? "seed_"+std::to_string(n-SEED) : "t_"+itemImg(n)); }
static void drawDrop(const CDrop& d, double x, double y) { const R& s = d.item == GEM ? G.get(d.n >= 25 ? "gem_25" : d.n >= 10 ? "gem_10" : d.n >= 5 ? "gem_5" : "gem_1") : itemSpr(d.item); R f = gearFit(s, 16); G.draw(s, int(std::round(x-f.w/2.)), int(std::round(y-f.h/2.)), f.w, f.h); }
static void drawWorld() {
  SDL_SetRenderTarget(G.r, low); const int cx = int(std::round(camX)), cy = int(std::round(camY)); const double gy = GY*T-cy, now = secs();
  for (int y = 0; y < H; y += 2) { double q = double(y)/H; G.fill(0, y, W, 2, unsigned(0x0b+q*8)<<16|unsigned(0x2a+q*26)<<8|unsigned(0x26+q*20)); }
  auto layer = [&](const char* n, double f, double b) { const R& s = G.get(n); double o = std::fmod(std::fmod(cx*f, s.w)+s.w, s.w); for (int x = int(std::floor(-o)); x < W; x += s.w) G.draw(s, x, int(std::round(b-s.h)), s.w, s.h); };
  layer("layer_far", .25, std::max(gy, gy*.7+H*.186)+12); layer("layer_near", .5, std::max(gy, gy*.9+H*.06)+14);
  std::vector<std::pair<int,int>> lamps;
  for (int j = std::max(0, fdiv(cy)); j <= std::min(WH-1, fdiv(cy+H)); j++) for (int i = std::max(0, fdiv(cx)); i <= std::min(WW-1, fdiv(cx+W)); i++) {
    const int key = j*WW+i, k = tiles[key], x = i*T-cx, y = j*T-cy, v = (i*7+j*13+(i*j&3))%3, E = joins(k) ? sides(i, j, isFull) : -1; const bool clear = k == GLASS || k == LOCK || k == ATM || k == SUGARCANE || k == CHANDELIER; auto d = dmg.find(key); auto tr = trees.find(key);
    if (walls[key] && (!solid(k) || clear || E != 0)) { G.draw(edgeOf(walls[key], sides(i, j, isWall), v), x, y, T, T); if (!solid(k) || clear) for (int z : {2}) { if (solid(at(i, j-1))) G.fill(x, y, T, z, 0, 30); if (solid(at(i-1, j))) G.fill(x, y, z, T, 0, 30); if (solid(at(i+1, j))) G.fill(x+T-z, y, z, T, 0, 30); } }
    if (k) { const R& s = E >= 0 ? edgeOf(k, E, v) : itemSpr(k); auto q = pop.find(key); int z = q == pop.end() ? 0 : int(std::round(q->second/.14*5)), sh = d != dmg.end() && d->second.t > 3.94 ? (d->second.n%2 ? 1 : -1) : 0; if (s.w) G.draw(s, x-z+sh, y-z, T+2*z, T+2*z); else { G.fill(x-z+sh, y-z, T+2*z, T+2*z, itemCol(k, 1) ? itemCol(k, 1) : 0x203040); G.fill(x-z+sh+2, y-z+2, T+2*z-4, T+2*z-4, itemCol(k, 0) ? itemCol(k, 0) : 0x6090c0); } if (itemGlow(k)) lamps.push_back({x+16, y+16}); if (k == ATM) { auto ai = atms.find(key); bool rdy = ai != atms.end() && ai->second <= now; if (rdy) { lamps.push_back({x+16, y+16}); if (int(now*3)%2) G.fill(x+22, y+11, 2, 2, 0xa8ff70); } else G.fill(x+22, y+11, 2, 2, 0xe04040); } }
    if (tr != trees.end()) { auto& t = tr->second; double q = 1-(t.end-now)/t.total; string a = std::to_string(t.k); G.draw(G.get(q >= 1 ? "ripe_"+a+"_"+std::to_string(t.n) : "tree_"+a+"_"+std::to_string(std::clamp(int(q*4), 0, 3))), x+(d != dmg.end() && d->second.t > 3.85), y, T, T); }
    else if (d != dmg.end()) G.draw(G.get("t_crack"+std::to_string(std::clamp(int(std::ceil(3.*d->second.n/d->second.hp)), 1, 3))), x, y, T, T); }
  for (auto& [x, y] : lamps) { R d{x-64, y-64, 128, 128}; SDL_RenderCopy(G.r, glow, nullptr, &d); }
  for (auto& [id, d] : drops) drawDrop(d, d.x-cx, d.cy-cy-1+(d.cy == d.y ? sin(d.t*4)*1.5 : 0));
  for (auto& [id, o] : others) drawPerson(o, cx, cy); std::vector<rig::M> M; if (ready) M = drawPerson(pl, cx, cy);
  for (auto& f : fly) if (Entity* o = who(f.who)) { double q = f.t*f.t; drawDrop(f.d, f.d.x+(o->x-f.d.x)*q-cx, f.d.y+(o->y-16-f.d.y)*q-cy); }
  for (auto& b : bits) G.fill(int(std::round(b.x))-cx, int(std::round(b.y))-cy, b.s, b.s, b.c);
  for (auto& s : sparks) { double q = s.t/s.l; if (q < .88 || int(s.t*30)%2) { const R& r = G.get("star_"+std::to_string(std::min(2, s.z+(q > .45)+(q > .75)))); G.draw(r, int(std::round(s.x-r.w/2.))-cx, int(std::round(s.y-r.h/2.))-cy, r.w, r.h); } }
  for (auto& [id, o] : others) drawTag(o, cx, cy); if (ready) drawTag(pl, cx, cy);
  if (ready && tool != WRENCH && mouse.inside) { auto [x, y] = toWorld(mouse.x, mouse.y); int i = fdiv(x), j = fdiv(y); if (reach(i, j)) { G.col(0xffffff, mouse.world ? 190 : 76); R d{i*T-cx, j*T-cy, T, T}; SDL_RenderDrawRect(G.r, &d); } }
  if (bones && ready) { auto to = [&](int n) { double u = M[n].e-10.5+40.5; if (pl.face) u = BW-u; return SDL_Point{int(std::round(pl.x))-cx-40+int(u), int(std::round(pl.y))-cy-60+int(M[n].f-34+60)}; }; for (int i = 0; i < rig::NB; i++) { auto a = to(i); G.col(0x5fe0ff); if (rig::BONES[i].parent >= 0) { auto b = to(rig::BONES[i].parent); SDL_RenderDrawLine(G.r, a.x, a.y, b.x, b.y); } } for (int i = 0; i < rig::NB; i++) { auto a = to(i); G.fill(a.x, a.y, 1, 1, 0xffffff); } }
  SDL_SetRenderTarget(G.r, nullptr); R d{0, 0, int(W*S), int(H*S)}; SDL_RenderCopy(G.r, low, nullptr, &d);
}
static void bubble(R b, int p, int ax, int a) { auto rr = [&](unsigned c, int x, int y, int w, int h) { G.fill(x, y, w, h, c, a); }; rr(0x10161c, b.x+p, b.y, b.w-2*p, b.h); rr(0x10161c, b.x, b.y+p, b.w, b.h-2*p); rr(0xffffff, b.x+p, b.y+p, b.w-2*p, b.h-2*p); rr(0xc4d8e8, b.x+p, b.y+b.h-2*p, b.w-2*p, p); if (ax >= 0) for (int i = 0; i < 4; i++) { int u = (4-i)*p; rr(0x10161c, ax-u-p, b.y+b.h-p+i*p, 2*u+2*p, p); rr(i ? 0xffffff : 0xc4d8e8, ax-u, b.y+b.h-p+i*p, 2*u, p); } }
static void drawTalk() {
  const int P = G.P, f = G.small(); for (auto& q : floats) G.center(q.s, int((q.x-camX)*S), int((q.y-camY)*S), f, 0xffffff, 0x10161c, int(255*std::min(1., q.t*2)));
  std::vector<R> boxes; auto one = [&](const Entity& e) { if (e.say.t <= 0) return; auto L = Gfx::wrap(e.say.s, 95*P, f); int w = 0; for (auto& l : L) w = std::max(w, Gfx::width(l, f)); R b{0, 0, w+10*P, int(L.size())*12*f+6*P}; int ax = int((e.x-camX)*S); b.x = std::clamp(ax-b.w/2, 3*P, std::max(3*P, VW-b.w-3*P)); int y0 = b.y = int((e.y-camY-headTop(e)-5)*S)-b.h-4*P; for (int n = 0; n < 8; n++) { auto o = std::find_if(boxes.begin(), boxes.end(), [&](const R& q) { return SDL_HasIntersection(&q, &b); }); if (o == boxes.end()) break; b.y = o->y-b.h-3*P; } b.y = std::max(3*P, b.y); boxes.push_back(b);
    int a = int(255*std::min(1., e.say.t*3)); bubble(b, P, b.y == y0 ? ax : -1, a); for (size_t i = 0; i < L.size(); i++) G.center(L[i], b.x+b.w/2, b.y+4*P+int(i)*12*f+f, f, 0x10161c, -1, a); }; one(pl); for (auto& o : others) one(o.second); }

// ---------- interface ----------
// Buttons are drawn and tested in one go. A press belongs to the topmost thing drawn under it last frame.
static std::vector<R> hot, hotPrev; static bool chatOpen = false, drawer = false, store = false, worldsOpen = false; static string typed; static int storeY = 0, drawerY = 0, logY = 0, tab = 0;
struct Button { string s; std::function<void()> f; bool buy = false; }; static struct { bool open = false, mixes = false, main = false; string title, text; int icon = 0; std::vector<Button> b; int y = 0; } dlg;
static bool same(const R& a, const R& b) { return a.x == b.x && a.y == b.y && a.w == b.w && a.h == b.h; }
static bool over(const R& r) { return mouse.inside && in(r, mouse.x, mouse.y); }
static bool pressing(const R& r) { hot.push_back(r); return mouse.down && !mouse.world && same(mouse.owner, r); }
static bool click(const R& r) { hot.push_back(r); return mouse.up && same(mouse.owner, r) && in(r, mouse.x, mouse.y); }
static void typing() { bool on = chatOpen || worldsOpen; if (on && !SDL_IsTextInputActive()) SDL_StartTextInput(); if (!on && SDL_IsTextInputActive()) SDL_StopTextInput(); }
static void openChat(bool v) { chatOpen = v; typed.clear(); logY = 0; keys.clear(); typing(); }
static void showLobby() { if (!worldsOpen) { worldsOpen = true; typed = conf["lastw"].s.empty() ? "START" : conf["lastw"].s; } chatOpen = store = dlg.open = false; keys.clear(); typing(); }
static void bought() { dlg.open = false; }
static void enter(string n) { static const std::pair<const char*, const char*> TR[] = {{"İ","I"},{"ı","I"},{"Ş","S"},{"ş","S"},{"Ğ","G"},{"ğ","G"},{"Ü","U"},{"ü","U"},{"Ö","O"},{"ö","O"},{"Ç","C"},{"ç","C"}}; for (auto& [a, b] : TR) for (size_t p; (p = n.find(a)) != string::npos;) n.replace(p, strlen(a), b);
  string o; for (char c : n) if (c != ' ') o += char(toupper((unsigned char)c)); if (o.empty() || o.size() > 16 || !std::all_of(o.begin(), o.end(), [](unsigned char c) { return isalnum(c) && c < 128; })) return toast("Sadece harf ve rakam kullan"); goWorld = o; worldsOpen = false; typing(); send(J::obj({{"t","enter"}, {"w",o}})); }
static void leaveWorld() { goWorld.clear(); worldName.clear(); ready = false; send(J::obj({{"t","exit"}})); }
static void dialog(string title, string text, std::vector<Button> b, int icon = 0) { dlg.open = true; dlg.mixes = dlg.main = false; dlg.y = 0; dlg.title = std::move(title); dlg.text = std::move(text); dlg.b = std::move(b); dlg.icon = icon; }
static void shut() { dlg.open = false; }
static void named(const string& s) { namedS = s; namedT = 1.5; }
static void itemMenu(int n) { int b_id = isSeed(n) ? n-SEED : n; string info = itemInfo(b_id), wear = itemWear(b_id); string s = n > GEAR ? info+" Nadirlik: "+std::to_string(itemRare(b_id))+"." : isSeed(n) ? "Bir bloğun üstüne ek. "+clockS(itemGrow(b_id))+" içinde büyür. Büyüyen ağaca başka bir tohum ekerek karıştırabilirsin." : std::to_string(itemHp(b_id))+" vuruşta kırılır"+(itemLock(b_id) || n == ATM || itemDecor(b_id) ? ". "+info : ", en çok "+std::to_string(itemGem(b_id))+" gem çıkarır."+(n == LAVA ? " Dokunanı yakar." : itemBg(b_id) ? " Arkaya yerleşir." : ""));
  std::vector<Button> b; auto cmd = [n](const char* t, int c) { send(J::obj({{"t",t}, {"item",n}, {"n",c}})); shut(); }; if (n > GEAR) b.push_back({pl.worn(wear.c_str()) == n ? "Çıkar" : "Giy", [cmd] { cmd("wear", 1); }}); b.push_back({n > GEAR ? "Yere bırak" : "1 tane bırak", [cmd] { cmd("toss", 1); }}); if (n < GEAR) b.push_back({"Hepsini bırak", [cmd, n] { cmd("toss", inv[n]); }});
  b.push_back({"Çöpe at", [cmd, n] { dialog(itemName(n), "Elindeki "+std::to_string(inv[n])+" tane silinsin mi? Geri alınamaz.", {{"Sil", [cmd, n] { cmd("trash", inv[n]); }}, {"Vazgeç", shut}}, n); }}); b.push_back({"Kapat", shut}); dialog(itemName(n), s, b, n); }
static void peopleMenu() { string s = owner.empty() ? "" : "Sahibi: "+owner+". "; s += "Buradakiler: "+pl.name+" (sen)"; for (auto& o : others) s += ", "+o.second.name; dialog(worldName, s, {{"Kapat", shut}}); }
static void openStore() { store = true; storeY = 0; shut(); keys.clear(); }
static void mainMenu() { dialog(worldName, "", {{"Exit World", [] { shut(); leaveWorld(); }}, {"Shop", openStore}, {"Respawn", [] { shut(); die(); }}, {"Back", shut}}); dlg.main = true; }
static void mixMenu() { dialog("Karışımlar", "", {{"Kapat", shut}}); dlg.mixes = true; }
static int slotCount() { return std::max(38, (int(order.size())+2+7)/8*8-2); }
static void pickSlot(int i) { if (i < 2) tool = i ? WRENCH : FIST; else if (i-2 < int(order.size()) && order[i-2]) { held = order[i-2]; tool = ITEM; } named(tool == ITEM ? itemName(held) : tool == FIST ? "Yumruk" : "İngiliz anahtarı"); }
static void icon(int n, int x, int y, int box) { const R& s = itemSpr(n); if (!s.w) { int b = isSeed(n) ? n-SEED : n; G.fill(x+box/8, y+box/8, box*3/4, box*3/4, itemCol(b, 1) ? itemCol(b, 1) : 0x203040); G.fill(x+box/6, y+box/6, box*2/3, box*2/3, itemCol(b, 0) ? itemCol(b, 0) : 0x6090c0); return; } int m = std::max(s.w, s.h); double k = m <= 16 ? box/16. : double(box)/m; int w = int(s.w*k), h = int(s.h*k); G.draw(s, x+(box-w)/2, y+(box-h)/2, w, h); }
static bool textButton(const R& r, const string& s, const char* skin, int line, int f) { bool c = click(r), p = mouse.down && same(mouse.owner, r) && over(r); G.tint(p ? 210 : 255); G.panel(skin, r); G.tint(255); G.center(s, r.x+r.w/2, r.y+(r.h-7*f)/2+(p ? G.P : 0), f, 0xffffff, line); return c; }
static bool iconButton(const string& n, int x, int y, int k) { const R& s = G.get(n); R r{x, y, s.w*k, s.h*k}; bool c = click(r); int d = mouse.down && same(mouse.owner, r) ? G.P/2 : 0; G.draw(s, x, y+d, r.w, r.h); return c; }
static void slotCell(int i, int x, int y, const R* clip) { const int P = G.P; R r{x, y, 22*P, 22*P}; int n = i < int(order.size()) ? order[i] : 0; G.draw(tool == ITEM && n && n == held ? "ui_cellBlank_1" : "ui_cellBlank_0", x, y, P); R h = r; if (clip && !SDL_IntersectRect(&r, clip, &h)) return; bool c = click(h); if (!n) return; icon(n, x+3*P, y+3*P, 16*P); int f = G.small(), cnt = inv[n]; if (cnt > 1 || n < GEAR) { string s = std::to_string(cnt); G.text(s, x+20*P-Gfx::width(s, f), y+19*P-7*f, f); }
  if (n > GEAR && pl.worn(item(n)->wear) == n) { G.fill(x+3*P, y+3*P, 5*P, 5*P, 0x0b3f0a); G.fill(x+4*P, y+4*P, 3*P, 3*P, 0x4ee016); }
  if (c) { if (tool == ITEM && held == n) return itemMenu(n); if (i >= 6) { auto o = std::find(order.begin(), order.end(), held); int q = o == order.end() || o-order.begin() >= 6 || tool != ITEM ? 5 : int(o-order.begin()); if (int(order.size()) < 6) order.resize(6); std::swap(order[q], order[i]); } held = n; tool = ITEM; named(itemName(n)); } }
static void drawHud(double dt) {
  const int P = G.P, f = G.small(), m = 6*P; const bool block = store || worldsOpen;
  if (iconButton("ui_chat", m, m, P)) openChat(!chatOpen);
  if (!local && ws.st != net::Client::Open) G.text("Bağlanıyor", m+26*P, m+7*P, f, 0xf4c020);   // only when something is wrong
  int x = VW-m-20*P; if (iconButton("ui_menu", x, m, P)) dlg.open ? shut() : mainMenu(); x -= 23*P; if (iconButton("ui_people", x, m, P)) dlg.open ? shut() : peopleMenu(); x -= 23*P; bool shop = iconButton("ui_shop", x, m, P);
  { string s = std::to_string(gems); int w = Gfx::width(s, P)+18*P; R r{x-3*P-w, m+P, w, 18*P}; if (click(r)) shop = true; G.panel("field", r); G.text(s, r.x+r.w-5*P-Gfx::width(s, P), r.y+6*P, P); gemPop = std::max(0., gemPop-dt); int z = gemPop > 0 ? P/2 : 0; const R& g = G.get("gem_5"); G.draw(g, r.x-7*P-4*z, r.y+P-4*z, 18*P+8*z, 16*P+8*z); }
  if (shop) openStore();
  G.alpha(goal >= zMax ? 100 : 255); if (iconButton("ui_zoomIn", VW-m-18*P, m+24*P, P)) setZoom(goal+1); G.alpha(goal <= zMin ? 100 : 255); if (iconButton("ui_zoomOut", VW-m-18*P, m+44*P, P)) setZoom(goal-1); G.alpha(255);
  // chat
  const int lw = std::min(215*P, VW-2*m-(VW < 420*P ? 30*P : 150*P)), lh = 12*f; int ly = m+24*P;
  if (chatOpen) { R in{m, ly, lw-48*P, 19*P}, go{m+lw-45*P, ly, 45*P, 19*P}; click(in); G.panel("field", in); string s = typed; while (Gfx::width(s, f) > in.w-12*P) { size_t i = 0; ::next(s, i); s.erase(0, i); } bool blink = SDL_GetTicks64()/500%2; G.text(typed.empty() ? "Mesaj yaz" : s, in.x+6*P, in.y+(in.h-7*f)/2, f, typed.empty() ? 0x8ba0b4 : 0xffffff); if (blink) G.fill(in.x+6*P+(typed.empty() ? -2*f : Gfx::width(s, f)), in.y+5*P, f, in.h-10*P, 0xffffff);
    if (textButton(go, "Gönder", "blue", 0x0c2444, f)) { SDL_Event e{}; e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_RETURN; SDL_PushEvent(&e); } ly += 22*P; }
  { R box{m, ly, lw, std::min(125*P, VH-ly-70*P)}; if (chatOpen) { hot.push_back(box); G.panel("field", box); } struct Row { string s; int who; bool sys, me; int a; string time; }; std::vector<Row> rows; size_t from = chatOpen || logs.size() < 5 ? 0 : logs.size()-5;
    for (size_t i = 0; i < logs.size(); i++) { auto& l = logs[i]; l.age += dt; if (i < from) continue; int a = chatOpen ? 255 : int(255*std::clamp((9.6-l.age)/.6, 0., 1.)); if (!a) continue; string h = l.who.empty() ? "" : "<"+l.who+"> "; auto w = Gfx::wrap(h+l.s, lw-(chatOpen ? 46*P : 0), f); for (size_t k = 0; k < w.size(); k++) rows.push_back({w[k], k ? 0 : int(h.size()), l.who.empty(), l.me, a, k ? "" : l.time}); }
    int y = box.y+(chatOpen ? 6*P : 2*P), room = (box.h-10*P)/lh, skip = 0; if (chatOpen) { int maxS = std::max(0, int(rows.size())-room); if (over(box) && mouse.wheel) { logY = std::clamp(logY+mouse.wheel, 0, maxS); mouse.wheel = 0; } skip = std::max(0, maxS-logY); }
    for (size_t i = skip; i < rows.size() && (!chatOpen || int(i)-skip < room); i++, y += lh) { auto& q = rows[i]; int tx = m+(chatOpen ? 6*P : 0); string head = q.s.substr(0, std::min<size_t>(q.who, q.s.size())), rest = q.s.substr(head.size()); G.text(head, tx, y, f, q.me ? 0xffd76a : 0x8fd4ff, 0x10161c, q.a); G.text(rest, tx+Gfx::width(head, f), y, f, q.sys ? 0xffe28a : 0xffffff, 0x10161c, q.a); if (chatOpen && !q.time.empty()) G.text(q.time, m+lw-6*P-Gfx::width(q.time, f), y, f, 0x8ba0b4); } }
  // on-screen controls, 3 screen pixels to every 2 of the rest of the HUD
  const int k = std::max(1, P*3/2), b = 24*k, py = VH-m-b; auto pad = [&](const char* n, int px) { R r{px, py, b, b}; bool on = pressing(r); if (on) G.tint(255); else G.alpha(235); G.draw(string("ui_")+n, px, py+(on ? P : 0), k); G.alpha(255); return on && over(r); }; pads.left = pad("left", m); pads.right = pad("right", m+b+5*P); pads.up = pad("up", VW-m-2*b-5*P); pads.fist = pad("fist", VW-m-b);
  // hotbar and inventory
  const int c = 22*P, bw = 8*c, bx = (VW-bw)/2, rowsN = drawer ? 3 : 0; int hy = VH-c*(1+rowsN)-(VW < bw+4*b+30*P ? b+9*P : 0); { R r{bx, hy, bw, c*(1+rowsN)}; hot.push_back(r); G.fill(r.x, r.y, r.w, r.h, 0x12263c); }
  { const R& s = G.get("ui_handle"); R r{(VW-s.w*P)/2, hy-s.h*P+P, s.w*P, s.h*P}; if (click(r)) drawer = !drawer; G.draw(s, r.x, r.y, r.w, r.h); if (namedT > 0) { namedT -= dt; G.center(namedS, VW/2, r.y-12*f, f, 0xffffff, 0x10161c, int(255*std::min(1., namedT*3))); } }
  for (int i = 0; i < 2; i++) { R r{bx+i*c, hy, c, c}; bool on = tool == (i ? WRENCH : FIST); G.draw(string(i ? "ui_cellWrench_" : "ui_cellFist_")+(on ? "1" : "0"), r.x, r.y, P); if (click(r)) pickSlot(i); } for (int i = 0; i < 6; i++) slotCell(i, bx+(i+2)*c, hy, nullptr);
  if (drawer) { R area{bx, hy+c, bw, 3*c}; int n = slotCount()-6, total = (n+7)/8*c; if (over(area) && mouse.wheel) { drawerY -= mouse.wheel*c/2; mouse.wheel = 0; } drawerY = std::clamp(drawerY, 0, std::max(0, total-area.h)); SDL_RenderSetClipRect(G.r, &area); for (int i = 0; i < n; i++) { int y = area.y+i/8*c-drawerY; if (y+c > area.y && y < area.y+area.h) slotCell(i+6, bx+i%8*c, y, &area); } SDL_RenderSetClipRect(G.r, nullptr); }
  // growth timer: tree under the mouse, else the one you stand in (or ATM timer)
  if (!block) { std::vector<std::pair<int,int>> cs; if (mouse.inside) { auto [wx, wy] = toWorld(mouse.x, mouse.y); cs.push_back({fdiv(wx), fdiv(wy)}); } cs.push_back({fdiv(pl.x), fdiv(pl.y-8)}); for (auto [i, j] : cs) { if (i<0 || i>=WW || j<0 || j>=WH) continue; int key = j*WW+i; auto t = trees.find(key); auto am = atms.find(key); if (t == trees.end() && am == atms.end()) continue; double left = t != trees.end() ? t->second.end-secs() : am->second-secs(), tot = t != trees.end() ? t->second.total : ATM_CD/1000.; string a = t != trees.end() ? string(item(t->second.k)->name)+" ağacı" : "ATM", s = left > 0 ? clockS(int(std::ceil(left)))+" kaldı" : t != trees.end() ? "Hazır, vur ve topla" : "Hazır, vur ve 560 gem al"; int w = std::max({64*P, Gfx::width(a, f), Gfx::width(s, f)})+12*P, h = 24*f+13*P; R r{std::clamp(int((i*T+16-camX)*S)-w/2, 3*P, std::max(3*P, VW-w-3*P)), std::max(3*P, int((j*T-camY-(i == fdiv(pl.x) && std::fabs(j*T+16-pl.y) < 40 ? 22 : 3))*S)-h), w, h}; G.panel("panel", r); G.center(a, r.x+w/2, r.y+5*P+f, f); G.center(s, r.x+w/2, r.y+5*P+13*f, f, 0xffe28a); int by = r.y+h-7*P; G.fill(r.x+6*P, by, w-12*P, 2*P, 0x0c1620); G.fill(r.x+6*P, by, int((w-12*P)*std::clamp(1-left/tot, 0., 1.)), 2*P, 0x4ee016); break; } }
}
static const char* const TABS[4] = {"one","lock","pack","wear"}; static const char* const TABN[4] = {"Öne Çıkanlar","Kilitler","Paketler","Kıyafetler"}; static const int TABI[4] = {201,20,14,206};
static void drawStore() {
  const int P = G.P, f = G.small(); hot.push_back({0,0,VW,VH}); G.fill(0, 0, VW, VH, 0x122c48, 246); R top{0, 0, VW, 38*P}; G.panel("steel", top); if (textButton({8*P, 9*P, 38*P, 20*P}, "Geri", "blue", 0x0c2444, f)) store = false; int tf = std::max(1, P*3/2); G.text("Mağaza", 54*P, 19*P-7*tf/2, tf);
  { string s = std::to_string(gems); int w = Gfx::width(s, P)+30*P; R r{VW-w-8*P, 9*P, w, 20*P}; G.panel("field", r); const R& g = G.get("gem_5"); G.draw(g, r.x+6*P, r.y+3*P, 14*P, 14*P*8/9); G.text(s, r.x+r.w-6*P-Gfx::width(s, P), r.y+7*P, P); }
  const int ty = 42*P; { int full = 0; for (auto n : TABN) full += Gfx::width(n, f)+30*P; const bool narrow = full > VW-14*P; int x = 7*P; G.fill(0, ty+25*P, VW, 2*P, 0x8cd0ff); for (int i = 0; i < 4; i++) { bool label = !narrow || i == tab; R r{x, ty, (label ? Gfx::width(TABN[i], f)+29*P : 24*P), 26*P}; if (click(r)) { tab = i; storeY = 0; } G.panel(i == tab ? "blue" : "grey", r); icon(TABI[i], x+4*P, ty+5*P, 16*P); if (label) G.text(TABN[i], x+23*P, ty+13*P-7*f/2, f, 0xffffff, i == tab ? 0x0c2444 : 0x14181c); x += r.w+P; } }
  R area{0, ty+27*P, VW, VH-ty-27*P}; std::vector<COffer> L;
  if (!catShop.empty()) { for (auto& o : catShop) if (o.cat == TABS[tab]) L.push_back(o); }
  else { for (auto& o : SHOP) if (!strcmp(o.cat, TABS[tab])) { const Item* I = o.item ? item(o.item) : nullptr; string nm = o.item == ATM ? "ATM Paketi" : o.item == XMAS_BLOCK ? "Yılbaşı Paketi" : o.item == SUGARCANE ? "Sugarcane Paketi" : o.item == CHANDELIER ? "Chandelier Paketi" : o.item == EMERALD_BLK ? "Zümrüt Paketi" : o.item == SAPPHIRE_BLK ? "Safir Paketi" : o.item == NEON_BLK ? "Neon Paketi" : o.item == ROYAL_BLK ? "Kraliyet Paketi" : o.item == CANDY_BLK ? "Şeker Paketi" : I ? I->name : "Tohum Paketi"; string inf = o.seeds ? "İçinden rastgele 5 tohum çıkar." : (I && I->info && *I->info) ? I->info : "Yerleştirmeye hazır blok."; bool gld = o.item == PICKAXE || o.item == XMAS_BLOCK || o.item == DIAMOND_SWORD || o.item == ROYAL_BLK || o.item == CHANDELIER; L.push_back({o.id, o.cat, nm, inf, o.price, o.item, o.count, o.seeds, o.rareItem, o.rareChance, gld}); } }
  const int cw = 84*P, ch = 110*P, gap = 6*P, cols = std::max(1, std::min((VW-14*P+gap)/(cw+gap), 6)), total = (int(L.size())+cols-1)/cols*(ch+gap)+14*P, x0 = std::max(7*P, (VW-std::min(cols, std::max(cols, int(L.size())))*(cw+gap)+gap)/2);
  if (!dlg.open && mouse.wheel) { storeY -= mouse.wheel*24*P; mouse.wheel = 0; } storeY = std::clamp(storeY, 0, std::max(0, total-area.h)); SDL_RenderSetClipRect(G.r, &area);
  for (size_t i = 0; i < L.size(); i++) { const COffer& o = L[i]; R r{x0+int(i)%cols*(cw+gap), area.y+8*P+int(i)/cols*(ch+gap)-storeY, cw, ch}, h; if (!SDL_IntersectRect(&r, &area, &h)) continue; bool c = click(h); const bool own = o.item && !itemWear(o.item).empty() && inv.count(o.item), poor = gems < o.price, gold = o.gold; const int cnt = o.item ? o.count : o.seeds, ic = o.item ? o.item : SEED+8; const string nm = o.title;
    G.panel(gold ? "gold" : "panel", r); G.draw(G.get(gold ? "raysg" : "rays"), r.x+4*P, r.y+4*P, r.w-8*P, 58*P); icon(ic, r.x+(r.w-48*P)/2, r.y+9*P, 48*P); if (cnt > 1) { string s = "x"+std::to_string(cnt); G.text(s, r.x+r.w-6*P-Gfx::width(s, P), r.y+52*P, P); }
    auto w = Gfx::wrap(nm, r.w-10*P, f); for (size_t k = 0; k < w.size() && k < 2; k++) G.center(w[k], r.x+r.w/2, r.y+(w.size() > 1 ? 66*P : 71*P)+int(k)*11*f, f, 0xffffff, gold ? 0x4a2c08 : 0x10161c);
    R pr{r.x+4*P, r.y+r.h-24*P, r.w-8*P, 20*P}; G.panel(own ? "grey" : poor ? "red" : "green", pr); if (own) G.center("Sende var", pr.x+pr.w/2, pr.y+10*P-7*f/2, f, 0xffffff, 0x14181c); else { string s = std::to_string(o.price); int pw = Gfx::width(s, P)+12*P, px = pr.x+(pr.w-pw)/2; const R& g = G.get("gem_5"); G.draw(g, px, pr.y+6*P, 9*P, 8*P); G.text(s, px+12*P, pr.y+7*P-P/2, P, 0xffffff, poor ? 0x380c0c : 0x0c3408); }
    if (c) { string info = o.info; if (own) info += " Bu eşya zaten sende."; else if (poor) info += " Bunun için "+std::to_string(o.price-gems)+" gem daha lazım."; std::vector<Button> b; string id = o.id; if (!own && !poor) b.push_back({std::to_string(o.price)+" gem'e al", [id] { send(J::obj({{"t","buy"}, {"id",id}})); }, true}); b.push_back({"Kapat", shut}); dialog((cnt > 1 && o.item ? std::to_string(cnt)+" " : "")+nm, info, b, ic); } }
  SDL_RenderSetClipRect(G.r, nullptr);
}
static void drawWorlds() {
  const int P = G.P, f = G.small(); hot.push_back({0,0,VW,VH}); G.fill(0, 0, VW, VH, 0x0c221f, 215); int y = VH/8; G.center("Dünya Seç", VW/2, y, 2*P); y += 24*P; for (auto& l : Gfx::wrap("Bir isim yaz. O dünya yoksa senin için açılır.", VW-20*P, f)) { G.center(l, VW/2, y, f, 0xc4dcee); y += 12*f; } y += 8*P;
  int w = std::min(210*P, VW-14*P), x = (VW-w)/2; R in{x, y, w-52*P, 24*P}; click(in); G.panel("field", in); G.text(typed, x+7*P, y+12*P-7*P/2, P); if (SDL_GetTicks64()/500%2) G.fill(x+7*P+Gfx::width(typed, P)+(typed.empty() ? 0 : P/2), y+6*P, P, 12*P, 0xffffff); if (textButton({x+w-49*P, y, 49*P, 24*P}, "Gir", "blue", 0x0c2444, P)) return enter(typed); y += 38*P;
  std::vector<std::pair<J, int>> row; int rw = 0; auto flush = [&]() -> bool { int bx = (VW-rw+5*P)/2; for (auto& [e, bw] : row) { R r{bx, y, bw, 32*P}; int n = e["c"].i(); bool c = textButton(r, "", "blue", 0, f); G.center(e["n"].s, bx+bw/2, y+7*P, P, 0xffffff, 0x0c2444); G.center(n ? std::to_string(n)+" kişi"+(e["o"] ? ", kilitli" : "") : "boş", bx+bw/2, y+19*P, f, 0xe2f2ff, 0x0c2444); if (c) { enter(e["n"].s); return true; } bx += bw+5*P; } y += 37*P; row.clear(); rw = 0; return false; };
  for (auto& e : lobby) { int bw = std::max(Gfx::width(e["n"].s, P), Gfx::width("99 kişi, kilitli", f)*(e["o"] ? 1 : 0))+22*P; bw = std::max(bw, 60*P); if (rw && rw+bw > VW-14*P && flush()) return; row.push_back({e, bw}); rw += bw+5*P; } flush();
  G.center(local ? "Çevrimdışı oynuyorsun" : ws.st == net::Client::Open ? "Sunucuya bağlı" : "Bağlanıyor", VW/2, VH-18*P, f, local ? 0x9aa6b2 : 0x8be46c);
}
static void drawDialog() {
  const int P = G.P, f = G.small(), w = std::min((dlg.main ? 120 : 190)*P, VW-12*P), iw = w-14*P, cols = dlg.main ? 1 : 2; auto L = Gfx::wrap(dlg.text, iw, f); const int bh = 21*P, br = (int(dlg.b.size())+cols-1)/cols, h = 26*P+int(L.size())*12*f+(L.empty() ? 0 : 5*P)+br*(bh+3*P)+(dlg.mixes ? int(std::size(RECIPES))*14*P+6*P : 0)+5*P; if (mouse.wheel && h > VH-12*P) { dlg.y = std::clamp(dlg.y-mouse.wheel*20*P, 0, h-VH+12*P); mouse.wheel = 0; }
  R r{(VW-w)/2, 6*P+(store || dlg.main ? std::max(0, (VH-h)/3) : 0)-dlg.y, w, h}; hot.push_back(r); G.panel("panel", r); int x = r.x+7*P, y = r.y+7*P; if (dlg.icon) { icon(dlg.icon, x, y-P, 16*P); G.text(dlg.title, x+21*P, y+4*P, P); } else if (dlg.main) G.center(dlg.title, VW/2, y+4*P, P); else G.text(dlg.title, x, y+4*P, P); y += 21*P; for (auto& l : L) { G.text(l, x, y, f, 0xffffff, -1); y += 12*f; } if (!L.empty()) y += 5*P;
  std::function<void()> run; for (size_t i = 0; i < dlg.b.size(); i++) { R b{x+int(i)%cols*(iw/2+P), y+int(i)/cols*(bh+3*P), dlg.main ? iw : iw/2-P, bh}; if (textButton(b, dlg.b[i].s, dlg.b[i].buy ? "green" : "blue", dlg.b[i].buy ? 0x0c3408 : 0x0c2444, f)) run = dlg.b[i].f; } y += br*(bh+3*P)+3*P;
  if (dlg.mixes) for (auto& q : RECIPES) { int X = x; for (int k = 0; k < 3; k++) { icon(SEED+q[k], X, y, 12*P); X += 14*P; string s = string(item(q[k])->name)+(k == 0 ? " +" : k == 1 ? " =" : ""); int tf = f > 1 && iw < 200*P ? std::max(1, f-1) : f; G.text(s, X, y+6*P-7*tf/2, tf, 0xffffff, -1); X += Gfx::width(s, tf)+3*P; } y += 14*P; }
  if (run) run(); }
static void drawUi(double dt) {
  hot.clear(); if (store || worldsOpen) { auto o = mouse.owner; auto w = mouse.wheel; mouse.owner = {-1,-1,-1,-1}; mouse.wheel = 0; if (!worldsOpen) drawHud(dt); mouse.owner = o; mouse.wheel = w; hot.clear(); pads.clear(); } else drawHud(dt);
  if (store) drawStore(); if (worldsOpen) drawWorlds(); if (dlg.open) drawDialog(); const int P = G.P, f = G.small();
  if (bannerT > 0) { bannerT -= dt; G.center(bannerS, VW/2, VH/4, 3*P, 0xffffff, 0x10161c, int(255*std::clamp(std::min(bannerT*2, (2.4-bannerT)*3), 0., 1.))); }
  if (toastT > 0) { toastT -= dt; int w = std::min(Gfx::width(toastS, f)+16*P, VW-8*P); R r{(VW-w)/2, store || worldsOpen ? VH-34*P : 32*P, w, 18*P}; G.panel("panel", r); G.center(toastS, VW/2, r.y+9*P-7*f/2, f); }
}

// ---------- input ----------
static void submit() {
  if (worldsOpen) return enter(typed); string s = World::clean(typed, 90); openChat(false);
  if (s == "/el" || s == "/wave") act("wave"); else if (s == "/ol") act("death"); else if (s == "/ah") act("hurt"); else if (s == "/karisim") mixMenu(); else if (s == "/kemik") bones = !bones;
  else if (s == "/ses") { snd.mute = !snd.mute; conf.set("mute", snd.mute); saveConf(); logLine(snd.mute ? "Ses kapandı." : "Ses açıldı."); }
  else if (s == "/bayrak") { pl.flag = pl.flag == "tr" ? "az" : "tr"; conf.set("flag", pl.flag); saveConf(); send(J::obj({{"t","flag"}, {"flag",pl.flag}})); }
  else if (s == "/yardim" || s == "/help") logLine("/karisim tohum karışımları, /ses sesi aç kapat, /bayrak bayrağı değiştir, /el el salla"); else if (!s.empty() && s[0] == '/') logLine("Bilinmeyen komut. /yardim yaz."); else if (!s.empty()) send(J::obj({{"t","chat"}, {"s",s}})); }
static void addText(const string& s) { size_t max = worldsOpen ? 16 : 90, n = 0; for (size_t i = 0; i < typed.size(); n++) ::next(typed, i); for (size_t i = 0; i < s.size() && n < max; n++) { unsigned c = ::next(s, i); if (c >= 32 && c != 127 && c != 0xFFFD) { if (worldsOpen && c >= 'a' && c <= 'z') c -= 32; utf8(typed, c); } } }
static void onEvent(const SDL_Event& e) {
  static double sx = 1, sy = 1; { int w, h; SDL_GetWindowSize(win, &w, &h); if (w && h) { sx = double(VW)/w; sy = double(VH)/h; } } static float wheelAcc = 0;
  switch (e.type) {
    case SDL_QUIT: quitting = true; break;
    case SDL_WINDOWEVENT: if (e.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) { resize(); centerCam = true; } if (e.window.event == SDL_WINDOWEVENT_FOCUS_LOST) keys.clear(); if (e.window.event == SDL_WINDOWEVENT_LEAVE) mouse.inside = false; if (e.window.event == SDL_WINDOWEVENT_ENTER) mouse.inside = true; break;
    case SDL_MOUSEMOTION: mouse.x = int(e.motion.x*sx); mouse.y = int(e.motion.y*sy); mouse.inside = true; break;
    case SDL_MOUSEBUTTONDOWN: { if (e.button.button != SDL_BUTTON_LEFT) break; mouse.x = int(e.button.x*sx); mouse.y = int(e.button.y*sy); mouse.down = true; mouse.world = true; mouse.owner = {-1,-1,-1,-1}; for (size_t i = hotPrev.size(); i--;) if (in(hotPrev[i], mouse.x, mouse.y)) { mouse.owner = hotPrev[i]; mouse.world = false; break; } if (!ready) mouse.world = false;
      if (mouse.world && tool == WRENCH) { auto [x, y] = toWorld(mouse.x, mouse.y); auto hit = [x = x, y = y](const Entity& o) { return std::fabs(x-o.x) < 14 && y < o.y+2 && y > o.y-46; }; if (hit(pl)) mainMenu(); else for (auto& o : others) if (hit(o.second)) { dialog(o.second.name, "Bu dünyada oynuyor.", {{"Kapat", shut}}); break; } } break; }
    case SDL_MOUSEBUTTONUP: if (e.button.button == SDL_BUTTON_LEFT) { mouse.x = int(e.button.x*sx); mouse.y = int(e.button.y*sy); mouse.down = mouse.world = false; mouse.up = true; } break;
    case SDL_MOUSEWHEEL: wheelAcc += e.wheel.preciseY; { int n = int(wheelAcc); wheelAcc -= n; mouse.wheel += n; } break;
    case SDL_TEXTINPUT: if (chatOpen || worldsOpen) addText(e.text.text); break;
    case SDL_KEYUP: case SDL_KEYDOWN: { const bool d = e.type == SDL_KEYDOWN; const SDL_Keycode k = e.key.keysym.sym; const auto sc = e.key.keysym.scancode; const bool cmd = e.key.keysym.mod & (KMOD_GUI|KMOD_CTRL);
      if (d && k == SDLK_F11 && !e.key.repeat) { SDL_SetWindowFullscreen(win, SDL_GetWindowFlags(win)&SDL_WINDOW_FULLSCREEN_DESKTOP ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP); break; }
      if (chatOpen || worldsOpen) { if (!d) break; if (k == SDLK_RETURN || k == SDLK_KP_ENTER) { if (!e.key.repeat) submit(); } else if (k == SDLK_ESCAPE) { if (chatOpen) openChat(false); } else if (k == SDLK_BACKSPACE) { while (!typed.empty() && (typed.back()&0xC0) == 0x80) typed.pop_back(); if (!typed.empty()) typed.pop_back(); if (cmd) typed.clear(); } else if (k == SDLK_v && cmd) { if (char* c = SDL_GetClipboardText()) { addText(c); SDL_free(c); } } break; }
      if (d && k == SDLK_ESCAPE) { if (dlg.open) shut(); else if (store) store = false; else if (drawer) drawer = false; else if (ready) mainMenu(); break; } if (store) break;
      if (!(d && cmd)) { if (sc == SDL_SCANCODE_LEFT || sc == SDL_SCANCODE_A) keys.left = d; if (sc == SDL_SCANCODE_RIGHT || sc == SDL_SCANCODE_D) keys.right = d; if (sc == SDL_SCANCODE_UP || sc == SDL_SCANCODE_W || sc == SDL_SCANCODE_SPACE) keys.up = d; if (sc == SDL_SCANCODE_X) keys.fist = d; }
      if (!d || cmd || e.key.repeat || !ready) break; if (k == SDLK_RETURN || k == SDLK_t) { openChat(true); SDL_FlushEvent(SDL_TEXTINPUT); } if (k >= SDLK_1 && k <= SDLK_8) pickSlot(k-SDLK_1); if (k == SDLK_e) drawer = !drawer; if (k == SDLK_q && tool == ITEM) send(J::obj({{"t","toss"}, {"item",held}, {"n",1}})); if (k == SDLK_PLUS || k == SDLK_EQUALS || k == SDLK_KP_PLUS) setZoom(goal+1); if (k == SDLK_MINUS || k == SDLK_KP_MINUS) setZoom(goal-1); break; }
  }
}
static void frame(double dt) {
  netTick(); if (ready) step(dt); if (S != goal) { S += (goal-S)*std::min(1., dt*14); if (std::fabs(goal-S) < .03) S = goal; view(); }
  double e = centerCam ? 1 : std::min(1., dt*8); centerCam = false; camX += (pl.x-W/2.-camX)*e; camY += (pl.y-H*.6-camY)*e; camX = W > WW*T ? (WW*T-W)/2. : std::clamp(camX, 0., double(WW*T-W)); camY = std::min(double(WH*T-H), camY);
  drawWorld(); if (ready) drawTalk(); drawUi(dt); if (mouse.wheel) { setZoom(goal+(mouse.wheel > 0 ? 1 : -1)); mouse.wheel = 0; } hotPrev = hot; mouse.up = false; G.sweep(); }
#include "selfcheck.hpp"

int main(int argc, char** argv) {
  bool off = false; string shots; int sw = 1100, sh = 680; for (int i = 1; i < argc; i++) { string a = argv[i]; if (a == "--offline") off = true; else if (a == "--server" && i+1 < argc) { string u = argv[++i]; useTls = false; if (u.rfind("https://", 0) == 0) { u.erase(0, 8); useTls = true; port = "443"; } else if (u.rfind("wss://", 0) == 0) { u.erase(0, 6); useTls = true; port = "443"; } else if (u.rfind("http://", 0) == 0) { u.erase(0, 7); port = "80"; } else if (u.rfind("ws://", 0) == 0) { u.erase(0, 5); port = "80"; } else port = "8123"; size_t s = u.find('/'); if (s != string::npos) u.resize(s); size_t c = u.rfind(':'); if (c != string::npos) { port = u.substr(c+1); u.resize(c); } host = u; if (port == "443") useTls = true; } else if (a == "--selfcheck" && i+1 < argc) shots = argv[++i]; else if (a == "--size" && i+1 < argc) sscanf(argv[++i], "%dx%d", &sw, &sh); else { printf("underlands [--server url|host:port] [--offline] [--size GxY]\n"); return a == "--help" ? 0 : 2; } }
  SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "nearest"); SDL_SetHint(SDL_HINT_MOUSE_FOCUS_CLICKTHROUGH, "1"); if (SDL_Init(SDL_INIT_VIDEO)) { fprintf(stderr, "SDL açılamadı: %s\n", SDL_GetError()); return 1; } if (SDL_InitSubSystem(SDL_INIT_AUDIO)) fprintf(stderr, "Ses yok: %s\n", SDL_GetError());
  win = SDL_CreateWindow("Underlands", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, sw, sh, SDL_WINDOW_RESIZABLE|SDL_WINDOW_ALLOW_HIGHDPI); if (win) G.r = SDL_CreateRenderer(win, -1, SDL_RENDERER_PRESENTVSYNC|SDL_RENDERER_TARGETTEXTURE); if (win && !G.r) G.r = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE); if (!G.r) { fprintf(stderr, "Pencere açılamadı: %s\n", SDL_GetError()); return 1; }
  SDL_SetWindowMinimumSize(win, 380, 420); SDL_SetRenderDrawBlendMode(G.r, SDL_BLENDMODE_BLEND); char* bp = SDL_GetBasePath(); string dir = string(bp ? bp : "")+"assets/"; SDL_free(bp); if (!G.load(dir)) { fprintf(stderr, "Çizimler bulunamadı: %s\n", dir.c_str()); return 1; }
  { std::vector<unsigned char> b(128*128*4); for (int y = 0; y < 128; y++) for (int x = 0; x < 128; x++) { double d = (std::hypot(x-63.5, y-63.5)-4)/60, a = d < 0 ? .15 : d < .5 ? .15-.2*d : d < 1 ? .1-.1*d : 0; unsigned char* p = &b[(y*128+x)*4]; p[0] = 255; p[1] = 165; p[2] = 60; p[3] = (unsigned char)(a*255); } glow = SDL_CreateTexture(G.r, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, 128, 128); SDL_UpdateTexture(glow, nullptr, b.data(), 512); SDL_SetTextureBlendMode(glow, SDL_BLENDMODE_ADD); }
  if (!shots.empty()) { prefs = shots+"/"; testSave(shots); } else if (char* p = SDL_GetPrefPath("Underlands", "Underlands")) { prefs = p; SDL_free(p); }
  { string t; J c; if (readFile(prefs+"settings.json", t) && J::parse(t, c) && c.t == J::Obj) conf = c; } if (conf["flag"].s == "az") pl.flag = "az"; snd.mute = conf["mute"].yes(); pl.x = SPAWN*T+16; pl.y = GY*T; SDL_StopTextInput(); if (shots.empty()) snd.open(); resize(); centerCam = true;
  if (off) goOffline(); else ws.start(host, port, useTls); int code = 0;
  if (!shots.empty()) code = selfcheck(shots); else { Uint64 last = SDL_GetPerformanceCounter(); while (!quitting) { SDL_Event e; while (SDL_PollEvent(&e)) onEvent(e); Uint64 n = SDL_GetPerformanceCounter(); double real = double(n-last)/SDL_GetPerformanceFrequency(); last = n; frame(std::min(.04, real)); SDL_RenderPresent(G.r); if (real < .002) SDL_Delay(4); } }
  saveLocal(); ws.close(); snd.close(); SDL_Quit(); return code;
}
