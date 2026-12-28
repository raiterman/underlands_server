// Underlands, the SDL2 game client.
//   underlands [--server host:port] [--offline]
// Joins the server when there is one, otherwise plays by the same rules on this machine.
#include "gfx.hpp"
#include "net.hpp"
#include "rig.hpp"
#include "steamworks.hpp"
#include "sim.hpp"
#include "update.hpp"
#if defined(__APPLE__)
#include <TargetConditionals.h>
#if TARGET_OS_IPHONE
extern "C" void underlands_ios_safe_area(SDL_Window*, int*, int*, int*, int*);
extern "C" void underlands_ios_kbd_init();
extern "C" int underlands_ios_kbd_visible();
extern "C" void underlands_ios_set_kbd(SDL_Window*, int);
#endif
#endif
#include <ctime>
#include <memory>
using namespace sim;
using std::string;

// ---------- state ----------
struct Say { string s; double t = 0; };
struct Entity { double x = 0, y = 0, tx = 0, ty = 0, vx = 0, vy = 0, t = 0, at = 0, aim = 0, squash = 0, tw = 0; bool ground = true, face = false; string act, name, flag = "tr"; int seq = 0, lv = 0; bool mod = false, hidden = false; std::map<string,int> wear; Say say; struct { double x = 0, y = 0, vy = 0, t = 0; bool on = false, walk = false, right = true; } pet; int worn(const char* k) const { auto i = wear.find(k); return i == wear.end() ? 0 : i->second; } bool shiny() const { const int k = worn("hand"); return k && k != ROD; } };
struct Me : Entity { int id = 0, hp = 4; double cool = 0, heal = 4, safe = 0, dying = 0, air = 0, want = 0, breath = 1, choke = 0, leap = 0; bool dbl = false, up = false, jumped = false; } pl;
struct CTree { int k, n; double end, total; }; struct CDrop { int id, item, n; double x, y, vy, cy, t; }; struct Crack { int n, hp; double t; };
struct Bit { double x, y, vx, vy, t; unsigned c; int s; }; struct Spark { double x, y, vx, vy, t, l; int z; }; struct Fly { CDrop d; int who; double t; }; struct Float { string s; double x, y, t; };
struct Log { string who, s, time; bool me; double age; };

static Gfx G; static Sound snd; static SDL_Window* win; static SDL_Texture *low, *glow; static int VW, VH;    // VW, VH: window in real pixels
static Map tiles(WW*WH), walls(WW*WH); static string worldName, owner, goWorld, prefs; static int spawnX = SPAWN, spawnY = GY - 1; static bool mine = false, can = false, newRules = false, ready = false, greeted = false, bones = false, quitting = false;
static std::map<int, CTree> trees; static std::map<int, CDrop> drops; static std::map<int, Crack> dmg; static std::map<int, double> pop; static std::map<int, Entity> others;
static std::map<int,int> inv; static std::vector<int> order; static int gems = 0, level = 0, xp = 0, xpGoal = 1; static double gemPop = 0;
// the Ringmaster, the task he gave, his fireworks, and the cloud of the Cloud Ring
static Entity npc; static bool npcOn = false; static struct { int stage = 0, need = 1, have = 0, item = 0, done = 0; double glow = 0; } quest;
struct Rocket { double x, y, vx, vy, wait, fuse; unsigned c; bool big; }; static std::vector<Rocket> rockets; static struct { double t = 0, y = 0; bool used = false, held = false; } puffy;
static void questTalk(int won, bool paid); static void fireworks(double x, double y, int n);
static std::vector<Bit> bits; static std::vector<Spark> sparks; static std::vector<Fly> fly; static std::vector<Float> floats; static std::vector<Log> logs; static std::vector<J> lobby;
static enum { FIST, WRENCH, ITEM } tool = FIST; static int held = 0; static J conf = J::obj();
static std::vector<J> friendsL;   // people on the world lock, only sent to its owner
static struct { int s = 0, v = 0, id = 0; string name; std::map<int,int> items[2]; bool ok[2] = {false, false}; double wait = 0; } deal;   // open trade; side 0 is mine
static struct { int item = 0, n = 0; bool typed = false; enum { OFFER, DROP, TRASH } what = OFFER; } amt;   // the "how many?" box
struct CGate { string label; bool open, on; }; static std::map<int, CGate> gates; struct CTune { int n; double at; }; static std::map<int, CTune> tunes; struct CSpin { int n = -1; bool turning = false; double t = 0; }; static std::map<int, CSpin> spins;
static struct { bool open = false, pub = true; int key = 0, cur = 0; string f[3]; } form;   // settings of a placed door
static bool noclip = false; static struct { double played = -1, age = 0, mute = 0, at = 0; } meInfo;
struct CMob { int kind, hp; double x, y, tx, ty; bool face; double t = 0, hurt = 0; }; static std::map<int, CMob> mobs; struct CLine { int key, s; double t; }; static std::map<int, CLine> lines;   // creatures near me, and who is fishing where
static struct { bool open = false, fresh = true; int cur = 0; double busy = 0; string f[3], err; } acnt; static string account; static bool hasAccounts = false, testing = false;   // the log-in window; fresh = registering
static bool titleOpen = true, enteredGame = false;
static struct { bool open = false, useAcc = false, pendingGuest = false, pendingAuth = false; int cur = 0; double busy = 0; string f[3], err; } loginUi;
static std::map<int, double> cooking;   // furnaces that are shut right now
static string cameFrom;   // the world Back returns to
static string toastS, bannerS, namedS; static double toastT = 0, bannerT = 0, namedT = 0;

static int at(int x, int y) { return x<0||x>=WW||y>=WH ? BEDROCK : y<0 ? 0 : tiles[y*WW+x]; }
// Dynamic item & shop catalog received from the server (falls back to compiled sim::ITEMS/SHOP offline)
struct CItem { int id = 0, hp = 0, grow = 0, gem = 0, rare = 0, power = 1; unsigned c[3] = {0,0,0}; string name, img, info, wear; bool bg = false, lock = false, decor = false, glow = false; };
struct COffer { string id, cat, title, info; int price = 0, item = 0, count = 0, seeds = 0, rareItem = 0; double rareChance = 0; bool gold = false, star = false; int cents = 0; std::vector<int> all; bool gear() const; };   // all = every item in it, gear = one thing to wear, so it is bought once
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
static bool itemGlow(int k) { if (auto* c = citem(k)) return c->glow; return isGlow(k); }
static unsigned itemCol(int k, int i) { if (auto* c = citem(k)) return c->c[i]; if (auto* it = item(k)) return it->c[i]; return 0; }
static bool clientIsItem(int n) { int b = isSeed(n) ? n-SEED : n; if (!hasItemId(b)) return false; if (isGear(n)) return !itemWear(b).empty(); if (isSeed(n)) return itemGrow(b) > 0; return itemGrow(b) > 0 || isFish(b) || itemLock(b) || b == ATM || itemDecor(b) || isSpecialTool(b); }
bool COffer::gear() const { return all.size() == 1 && !seeds && !itemWear(item).empty(); }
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
    o.title = q["title"].s; o.info = q["info"].s; o.gold = q["gold"].yes(); o.star = q["star"].yes();
    if (q["items"].t == J::Arr) { for (auto& v : q["items"].a) if (!v.a.empty()) o.all.push_back(v.a[0].i()); } else { if (o.item) o.all = {o.item}; o.star = o.item == DIAMOND_SWORD; if (o.item == ATM || o.item == XMAS_BLOCK || o.item == SUGARCANE || o.item == CHANDELIER) o.cat = "farm"; }   // servers before version 7
    catShop.push_back(std::move(o));
  }
}
static string itemName(int n) { return n == GEM ? "gem" : isSeed(n) ? itemBaseName(n-SEED)+" Seed" : itemBaseName(n); }
static string clockS(int s) { char b[16]; if (s >= 3600) snprintf(b, 16, "%d:%02d:%02d", s/3600, s/60%60, s%60); else snprintf(b, 16, "%d:%02d", s/60, s%60); return b; }
static double secs() { return SDL_GetTicks64()/1000.; }
static void toast(const string& s) { toastS = s; toastT = 2.2; }
static void saveConf() { writeFile(prefs+"settings.json", conf.str()); }
static void sfx(const char* n, int key = -1, double k = 0) { if (key >= 0 && std::hypot(key%WW*T-pl.x, key/WW*T-pl.y) > 420) return; snd.play(n, k); }
static void logLine(const string& s, const string& who = "", bool me = false) { time_t t = time(nullptr); char b[8]; strftime(b, 8, "%H:%M", localtime(&t)); logs.push_back({who, s, b, me, 0}); if (logs.size() > 60) logs.erase(logs.begin()); }

// ---------- connection ----------
static update::Updater upd; static bool noUpdate = false, back = false, restart = false; static double readyAt = 0;
static string adId; static int adPay = 0;   // set when the server pays for watching a video
static Steam steam;
static net::Client ws; static std::unique_ptr<Hub> local; static std::vector<J> inbox; static string host = "underlands.octotech.az", port = "443"; static bool useTls = true; static bool everOnline = false, wasOpen = false; static int retry = 0; static double retryAt = 0, hubTick = 0, hubSave = 0;
static void recvMsg(const J& m);
static void flushLocal() { while (!inbox.empty()) { auto q = std::move(inbox); inbox.clear(); for (auto& m : q) recvMsg(m); } }
static void send(const J& m) { if (local) { local->handle(1, m); flushLocal(); } else ws.send(m.str()); }
static void goOffline() { worldSize(false); J s; string t; if (readFile(prefs+"world.json", t) && !J::parse(t, s)) { rename((prefs+"world.json").c_str(), (prefs+"world.bozuk.json").c_str()); s = J(); toast("Save could not be read, a backup was kept"); } if (string b = prefs+"world.100x40.json", o; oldWorlds(s) && !readFile(b, o)) writeFile(b, t);
  string gn = conf["guestName"].s; if (gn.empty()) gn = "Guest";
  local = std::make_unique<Hub>(Env{[](int id, const J& m) { if (id == 1) inbox.push_back(m); }, nowMs, rnd}, s); local->hello(1, J::obj({{"t","hi"}, {"token",conf["offtoken"].s}, {"flag",pl.flag}, {"nick",gn}}), steam.on ? steam.id : "", steam.name); flushLocal(); }
static void saveLocal() { if (local && local->dirty() && writeFile(prefs+"world.json", local->save().str())) local->saved(); }
static void netTick() {
  steam.poll(secs(), [](const string& order, bool yes) { if (!yes) toast("Purchase cancelled"); if (!local) ws.send(J::obj({{"t","txn"}, {"order",order}, {"ok",yes}}).str()); });
  if (local) { double n = nowMs(); if (n-hubTick >= 66) { hubTick = n; local->tick(); flushLocal(); } if (n-hubSave > 4000) { hubSave = n; saveLocal(); } return; }
  ws.poll([](const string& s) { J m; if (J::parse(s, m)) recvMsg(m); });
  if (ws.st == net::Client::Open && !wasOpen && steam.ready(secs())) { wasOpen = everOnline = true; retry = 0; send(J::obj({{"t","hi"}, {"token",conf["token"].s}, {"flag",pl.flag}, {"nick",conf["guestName"].s}, {"plat",noUpdate ? "" : UNDERLANDS_PLATFORM}, {"back",back}, {"steam",steam.on ? steam.use() : ""}, {"session",steam.on ? "" : conf["session"].s}})); back = true; if (!goWorld.empty()) send(J::obj({{"t","enter"}, {"w",goWorld}})); }
  if (ws.st == net::Client::Closed) {
    if (wasOpen) { wasOpen = false; others.clear(); retryAt = secs()+.8; }
#ifndef UNDERLANDS_STEAM
    else if (!everOnline && testing) return goOffline();
#endif
    else if (retryAt == 0) { if (!everOnline) toast("Connecting to Bonk Worlds server..."); retryAt = secs()+std::min(5., .8*(1<<std::min(3, ++retry))); }
    if (retryAt && secs() >= retryAt) { retryAt = 0; ws.start(host, port, useTls); }
  }
}

// ---------- particles ----------
static void burst(int key, int k, int n) { const Item* I = item(k); if (!I || !I->c[0]) return; for (int i = 0; i < n; i++) bits.push_back({key%WW*T+rnd()*T, key/WW*T+rnd()*T, rnd()*150-75, -rnd()*160, .4+rnd()*.3, I->c[i%3], 1+i%3}); }
static void stars(double x, double y, int n) { for (int i = 0; i < n; i++) { double a = rnd()*6.28, v = 35+rnd()*95; sparks.push_back({x+cos(a)*5, y+sin(a)*5, cos(a)*v, sin(a)*v-45, 0, .45+rnd()*.45, rnd() < .5 ? 0 : 1}); } }
static double quake = 0;   // how long the picture still shakes after a blast
static void dust(int n) { for (int i = 0; i < n*2; i++) bits.push_back({pl.x+(i%2 ? 5 : -5), pl.y-1, (i%2 ? 1 : -1)*(15+rnd()*45), -rnd()*55, .18+rnd()*.15, i%3 ? 0xd8c8a8u : 0xa89878u, 1+i%2}); }

// ---------- messages from the server ----------
static void setGate(const J& m) { int key = m["key"].i(-1); if (key >= 0 && key < WW*WH) gates[key] = {m["label"].s, m["open"].yes(), m["on"].yes()}; }
static void setTune(const J& m) { int key = m["key"].i(-1), n = m["n"].i(); if (n > 0 && n <= NTUNES) tunes[key] = {n, secs()-m["ms"].num()/1000}; else tunes.erase(key); }
static Entity* who(int id) { if (id == pl.id) return &pl; auto i = others.find(id); return i == others.end() ? nullptr : &i->second; }
static bool goldHand(const J& m) { Entity* e = m["by"] ? who(m["by"].i()) : nullptr; return e && e->shiny(); }
static std::map<string,int> wearOf(const J& j) { std::map<string,int> r; for (auto& [k, v] : j.o) if (isGear(v.i()) && isItem(v.i())) r[k] = v.i(); return r; }
static Entity entity(const J& p) { Entity e; auto& s = p["s"].a; if (s.size() == 9) { e.x = e.tx = s[0].num(); e.y = e.ty = s[1].num(); e.face = s[4].yes(); e.seq = s[8].i(); } e.name = p["name"].s; e.flag = p["flag"].s; e.wear = wearOf(p["wear"]); e.lv = p["lv"].i(); e.mod = p["mod"].yes(); return e; }
static std::map<int, double> atms;
static void setAtm(const J& m) { int key = m["key"].i(-1); if (key < 0 || key >= WW*WH) return; double rem = m["rem"].num(-1); if (rem < 0) atms.erase(key); else atms[key] = secs()+rem/1000.; }
static void setTree(const J& m) { int key = m["key"].i(), k = m["k"].i(); if (k && item(k) && item(k)->grow) trees[key] = {k, std::clamp(m["n"].i(), 2, 5), secs()+m["rem"].num()/1000, std::max(1., m["total"].num()/1000)}; else trees.erase(key); }
static void setDrop(const J& d, bool settled = false) { int id = d["id"].i(), it = d["item"].t == J::Str ? GEM : d["item"].i(); if (it != GEM && !isItem(it)) return; auto o = drops.find(id); double cy = settled ? d["y"].num() : o != drops.end() ? o->second.cy : d["from"].num(), t = o != drops.end() ? o->second.t : 0; drops[id] = {id, it, d["n"].i(1), d["x"].num(), d["y"].num(), 0, cy, t}; }
static double camX = 0, camY = 0; static int W = 1, H = 1; static bool centerCam = false; static string sentS; static double sendT = 0;
static void readInv(const J& m) { inv.clear(); for (auto& [k, v] : m["inv"].o) if (clientIsItem(atoi(k.c_str())) && v.i() > 0) inv[atoi(k.c_str())] = v.i(); gems = m["gems"].i(); if (m["lv"]) { level = m["lv"].i(); xp = m["xp"].i(); xpGoal = std::max(1, m["need"].i(1)); } for (int& n : order) if (!inv.count(n)) n = 0; for (auto& [k, n] : inv) if (std::find(order.begin(), order.end(), k) == order.end()) { auto z = std::find(order.begin(), order.end(), 0); if (z == order.end()) order.push_back(k); else *z = k; } if (tool == ITEM && !inv.count(held)) tool = FIST; }
struct Boom { double x, y, t; int r; bool felt = false; }; static std::vector<Boom> booms;
static bool solidBox(double x, double y); static void openChat(bool v); static void openAcct(bool fresh); static void typing(); static void splash(double x, double y, int n) { for (int i = 0; i < n; i++) bits.push_back({x+rnd()*16-8, y-rnd()*4, rnd()*120-60, -50-rnd()*130, .3+rnd()*.3, i%3 ? 0x8cdcffu : 0xffffffu, 1+i%2}); } static void setNoclip(bool on); static void showLobby(); static void bought(); static void tradeMsg(const J& m); static void fitMsg(const J& m); static void setGate(const J& m); static void setTune(const J& m); static void openLogin(); static void openWorldClearDialog();
static string money(int n); static void choose(int q); static const std::vector<COffer>& offers();
static void recvMsg(const J& m) {
  const string& t = m["t"].s; int key = m["key"].i(-1); bool k = key >= 0 && key < WW*WH;
#ifndef UNDERLANDS_STEAM   // Steam does not allow rewards for watching ads
  if (t == "ad") { const string id = m["id"].s; if (id.size() == 32 && id.find_first_not_of("0123456789abcdef") == string::npos) { adId = id; adPay = std::max(0, m["n"].i()); } }
  else
#endif
  if (t == "adpaid") { gems = m["gems"].i(); toast("Video reward: +"+std::to_string(m["n"].i())+" gems!"); sfx("gem"); }
  else if (t == "hello") {
    adPay = 0; pl.mod = m["mod"].yes(); pl.name = m["name"].s; hasAccounts = m["accounts"].yes(); account = m["acc"].s;
    if (!account.empty()) { acnt.open = false; if (loginUi.open && loginUi.pendingAuth) { loginUi.open = false; loginUi.pendingAuth = false; loginUi.busy = 0; enteredGame = true; showLobby(); } }
    if (loginUi.open && loginUi.pendingGuest && account.empty()) {
      loginUi.pendingGuest = false; loginUi.busy = 0; loginUi.open = false; enteredGame = true;
      string gn = conf["guestName"].s; if (gn.empty()) gn = "Guest";
      if (gn != pl.name) send(J::obj({{"t","nick"}, {"name",gn}}));
      showLobby();
    }
    if (loginUi.open && loginUi.pendingAuth && account.empty()) {
      loginUi.pendingAuth = false;
      if (!hasAccounts) { loginUi.busy = 0; loginUi.err = "Server cannot verify accounts right now"; }
      else send(J::obj({{"t","login"}, {"name",loginUi.f[1]}, {"pass",loginUi.f[2]}}));
    }
    if (!m["steam"].yes() && !m["token"].s.empty()) { conf.set(local ? "offtoken" : "token", m["token"].s); saveConf(); }
    level = m["lv"].i(); xp = m["xp"].i(); xpGoal = std::max(1, m["need"].i(1)); if (level) gems = m["gems"].i();
  }
  else if (t == "auth") {
    acnt.busy = 0; loginUi.busy = 0; loginUi.pendingAuth = false;
    if (m["gone"].yes()) { conf.set("session", ""); conf.set("guest", false); saveConf(); }
    else if (m["ok"].yes()) {
      conf.set("session", m["session"].s); conf.set("acc", m["name"].s); conf.set("guest", false); saveConf();
      acnt.open = false; for (auto& q : acnt.f) q.clear();
      if (loginUi.open) { loginUi.open = false; loginUi.err.clear(); loginUi.f[2].clear(); enteredGame = true; showLobby(); }
      typing(); toast(m["fresh"].yes() ? "Account created. Welcome, "+m["name"].s+"!" : "Welcome back, "+m["name"].s+"!"); sfx("buy");
    } else { acnt.err = m["why"].s; loginUi.err = m["why"].s; sfx("no"); }
  }
  else if (t == "mobs") { std::set<int> on; for (auto& q : m["l"].a) { if (q.a.size() != 6) continue; const int id = q.a[0].i(); on.insert(id); auto [i, fresh] = mobs.try_emplace(id, CMob{q.a[1].i() ? 1 : 0, q.a[5].i(), q.a[2].num(), q.a[3].num(), q.a[2].num(), q.a[3].num(), q.a[4].i() != 0}); CMob& o = i->second; o.tx = q.a[2].num(); o.ty = q.a[3].num(); o.face = q.a[4].i() != 0; o.hp = q.a[5].i(); } std::erase_if(mobs, [&](auto& q) { return !on.count(q.first); }); }
  else if (t == "boom") { const int key = m["key"].i(), r = m["r"].i(1); const double x = key%WW*T+16, y = key/WW*T+16; booms.push_back({x, y, 0, r}); if (std::hypot(x-pl.x, y-pl.y) < 14*T) quake = std::min(.5, .22+r*.08); for (int n = 0; n < 30+r*16; n++) { const double a = rnd()*6.283, v = 60+rnd()*170*r; static const unsigned C[] = {0xffe860,0xff8818,0xd83018,0x504848}; bits.push_back({x, y, std::cos(a)*v, std::sin(a)*v-60, .4+rnd()*.5, C[n%4], n%3 ? 2 : 3}); } sfx("burn", key); sfx("break", key); }
  else if (t == "smack" || t == "slain") { auto i = mobs.find(m["id"].i()); if (i == mobs.end()) return; CMob& o = i->second; const bool dead = t == "slain"; for (int n = 0; n < (dead ? 22 : 7); n++) bits.push_back({o.x+rnd()*18-9, o.y-rnd()*(o.kind ? 10 : 28), rnd()*180-90, -40-rnd()*150, .4+rnd()*.4, o.kind ? n%2 ? 0x6c4888u : 0xa078c0u : n%3 ? 0x7cb060u : 0x4c6c9cu, 2}); if (std::hypot(o.x-pl.x, o.y-pl.y) < 420) snd.play(dead ? "break" : "hit", .5); if (dead) mobs.erase(i); else { o.hp = m["hp"].i(); o.hurt = .22; } }
  else if (t == "bob") { const int id = m["id"].i(), s = m["s"].i(); if (!s || !k) { lines.erase(id); return; } auto& l = lines[id]; const bool cast = l.key != key || !l.s; l = {key, s, 0}; if (cast) { splash(key%WW*T+16, key/WW*T+5, 6); sfx("splash", key); } if (s == 2) { splash(key%WW*T+16, key/WW*T+5, 8); if (id == pl.id) { floats.push_back({"!", key%WW*T+16., key/WW*T-10., 1.2}); snd.play("bite"); } } }
  else if (t == "catch") { const int id = m["id"].i(), n = m["item"].i(); if (Entity* e = who(id)) { splash(e->x+(e->face ? 40 : -40), e->y-4, 8); fly.push_back({CDrop{0, n, 1, e->x+(e->face ? 60 : -60), e->y-8, 0, 0, 0}, id, 0}); floats.push_back({itemName(n)+"!", e->x, e->y-52, 1.6}); if (id == pl.id) { toast("You caught: "+itemName(n)+". Sell it with INFO in your inventory"); sfx("pick"); } } }
  else if (t == "sold") { toast("Sold for "+money(m["n"].i())+" gems"); sfx("gem"); gemPop = .22; }
  else if (t == "ver") { if (!noUpdate) upd.start(m["v"].i(), host, port, useTls); }
  else if (t == "catalog") { loadCatalog(m); }
  else if (t == "packs") { offers(); std::erase_if(catShop, [](auto& o) { return o.cents > 0; }); for (auto& q : m["l"].a) { COffer o; o.id = q["id"].s; o.cat = "gems"; o.cents = q["cents"].i(); o.count = q["gems"].i(); o.title = q["name"].s; o.gold = true; o.info = "Paid through Steam in your own currency. The gems arrive as soon as Steam confirms the payment."; if (o.cents > 0) catShop.push_back(o); } }
  else if (t == "packpaid") { gems = m["gems"].i(); toast("Thank you! +"+money(m["n"].i())+" gems"); logLine("Gem pack received: "+money(m["n"].i())+" gems."); sfx("buy"); gemPop = .22; if (ready) stars(pl.x, pl.y-18, 30); }
  else if (t == "gift") { gems = m["gems"].i(); toast("You received "+money(m["n"].i())+" gems!"); logLine("You received "+money(m["n"].i())+" gems."); sfx("buy"); gemPop = .22; if (ready) stars(pl.x, pl.y-18, 30); }
  else if (t == "nick") { const int id = m["id"].i(); if (Entity* e = id ? who(id) : &pl) e->name = m["name"].s; }
  else if (t == "mod") { if (Entity* e = who(m["id"].i())) { e->mod = m["on"].yes(); if (e == &pl) { if (pl.mod) logLine("You are a moderator: /invis, /noclip, /kick name, /mute name minutes, /unmute name."); else setNoclip(false); } } }
  else if (t == "me") meInfo = {m["played"].num(), m["age"].num(), m["mute"].num(), secs()};
  else if (t == "invis") { pl.hidden = m["on"].yes(); toast(pl.hidden ? "Nobody can see you now" : "Everyone can see you again"); if (ready) stars(pl.x, pl.y-16, 14); }
  else if (t == "kicked") { goWorld.clear(); cameFrom.clear(); worldName.clear(); }
  else if (t == "xp") xp = m["xp"].i();
  else if (t == "lvl") { const int id = m["id"].i(), lv = m["lv"].i(); if (Entity* e = who(id)) { e->lv = lv; stars(e->x, e->y-18, 24); floats.push_back({"LEVEL "+std::to_string(lv)+"!", e->x, e->y-50, 2.4}); if (id == pl.id) { level = lv; logLine("You reached level "+std::to_string(lv)+" and earned "+std::to_string(m["n"].i())+" gems."); sfx("buy"); } else logLine(e->name+" reached level "+std::to_string(lv)+"."); } }
  else if (t == "fused") { toast("You got: "+std::to_string(m["n"].i())+" "+itemName(m["item"].i())); sfx("buy"); if (ready) stars(pl.x, pl.y-18, 24); choose(m["item"].i()); }
  else if (t == "love" && k) { const double x = key%WW*T+16, y = key/WW*T+16; if (m["win"].yes()) { stars(x, y, 30); floats.push_back({"Golden Love Crystal!", x, y-16, 2.4}); sfx("buy", key); } }
  else if (t == "cook" && k) { const double x = key%WW*T+16, y = key/WW*T+16; cooking[key] = 1.6; stars(x, y, 46); for (int i = 0; i < 40; i++) bits.push_back({x+rnd()*24-12, y-10, rnd()*170-85, -60-rnd()*210, .5+rnd()*.7, i%3 ? i%3 == 1 ? 0xffc030u : 0xfff4a8u : 0xff5a90u, 1+i%3}); sfx("buy", key); }
  else if (t == "lobby") { if (!goWorld.empty()) return; ready = false; deal.s = 0; others.clear(); drops.clear(); fly.clear(); bits.clear(); sparks.clear(); floats.clear(); tunes.clear(); mobs.clear(); lines.clear(); lobby = m["l"].a; if (enteredGame) showLobby(); }
  else if (t == "welcome") {
    npcOn = m["npc"].a.size() == 2; rockets.clear(); puffy = {}; if (npcOn) { npc = Entity(); npc.x = npc.tx = m["npc"].a[0].num(); npc.y = npc.ty = m["npc"].a[1].num(); npc.name = "Ringmaster"; npc.wear = {{"head",679}, {"shirt",206}, {"chest",720}, {"pants",731}, {"feet",741}, {"hand",284}, {"back",611}}; }
    if (!local) worldSize(m["map"].a.size() == size_t(OLD_W*OLD_H)); if (int(tiles.size()) != WW*WH) { tiles.assign(WW*WH, 0); walls.assign(WW*WH, 0); ready = false; }
    auto grab = [](const J& a, Map& o) { for (size_t i = 0; i < o.size() && i < a.a.size(); i++) { int v = a.a[i].i(); o[i] = v > 0 && v <= SHEET_END && hasItemId(v) && !isGear(v) ? v : 0; } }; grab(m["map"], tiles); grab(m["bg"], walls);
    spawnX = SPAWN; spawnY = GY - 1; if (m["spawn"].a.size() == 2) { spawnX = std::clamp(m["spawn"].a[0].i(SPAWN), 0, WW-1); spawnY = std::clamp(m["spawn"].a[1].i(GY-1), 0, WH-2); }
    if (worldName != m["world"].s) greeted = ready = false; worldName = goWorld = m["world"].s; owner = m["owner"].s; mine = m["mine"].yes(); newRules = m["can"].t == J::Bool; can = newRules ? m["can"].yes() : owner.empty() || mine; friendsL.clear(); deal.s = 0; conf.set("lastw", worldName); { J l = J::list({worldName}); for (auto& q : conf["recent"].a) if (q.s != worldName && !q.s.empty() && l.a.size() < 8) l.push(q); conf.set("recent", l); } saveConf(); cooking.clear(); mobs.clear(); lines.clear();
    gates.clear(); tunes.clear(); spins.clear(); for (auto& q : m["gates"].a) setGate(q); for (auto& q : m["tunes"].a) setTune(q); for (auto& q : m["spins"].a) if (q["n"].i(-1) >= 0) spins[q["key"].i()].n = q["n"].i(); form.open = false; amt.item = 0; trees.clear(); for (auto& q : m["trees"].a) setTree(q); atms.clear(); for (auto& q : m["atms"].a) setAtm(q); drops.clear(); for (auto& d : m["drops"].a) setDrop(d, true); dmg.clear(); others.clear(); for (auto& p : m["players"].a) others[p["id"].i()] = entity(p); pl.name = m["name"].s; pl.id = m["id"].i(); pl.mod = m["mod"].yes(); pl.hidden = m["hidden"].yes(); noclip &= pl.mod; pl.wear = wearOf(m["wear"]); readInv(m);
    if (!ready || solidBox(pl.x, pl.y)) { pl.x = spawnX*T+16; pl.y = (spawnY+1)*T; pl.vx = pl.vy = 0; centerCam = true; } if (m["at"].a.size() == 2) { pl.x = m["at"].a[0].num(); pl.y = m["at"].a[1].num(); pl.vx = pl.vy = 0; centerCam = true; } pl.pet.on = false; ready = true; sentS.clear();
    if (!greeted) { logLine("You entered "+worldName+"."); if (!owner.empty()) logLine(mine ? "This world is yours." : "This world is locked by "+owner+"."); bannerS = worldName; bannerT = 2.4; pl.hp = 4; pl.breath = 1; pl.dying = 0; pl.act.clear(); greeted = true; sfx("door"); } }
  else if (t == "spawn") { spawnX = std::clamp(m["x"].i(spawnX), 0, WW-1); spawnY = std::clamp(m["y"].i(spawnY), 0, WH-2); stars(spawnX*T+16, spawnY*T+16, 14); sfx("door"); }
  else if (t == "sync") {
    auto grab = [](const J& a, Map& o) { for (size_t i = 0; i < o.size() && i < a.a.size(); i++) { int v = a.a[i].i(); o[i] = v > 0 && v <= SHEET_END && hasItemId(v) && !isGear(v) ? v : 0; } };
    grab(m["map"], tiles); grab(m["bg"], walls); trees.clear(); atms.clear(); gates.clear(); tunes.clear(); spins.clear(); dmg.clear(); cooking.clear(); lines.clear(); pop.clear();
    drops.clear(); for (auto& d : m["drops"].a) setDrop(d, true);
    stars(pl.x, pl.y-16, 36); sfx("buy");
  }
  else if (t == "owner") { const bool news = owner.empty() != m["name"].s.empty(); owner = m["name"].s; mine = m["mine"].yes(); can = owner.empty() || mine || m["can"].yes(); friendsL = m["list"].a; if (news) { logLine(owner.empty() ? worldName+" is no longer locked." : worldName+" is now locked by "+owner+"."); sfx("door"); } }
  else if (t == "trade") tradeMsg(m);
  else if (t == "fit") fitMsg(m); else if (t == "gate" && k) setGate(m); else if (t == "tune" && k) setTune(m);
  else if (t == "tp") { pl.x = m["x"].num(); pl.y = m["y"].num(); pl.vx = pl.vy = 0; pl.pet.on = false; sentS.clear(); sfx("door"); stars(pl.x, pl.y-16, 8); }
  else if (t == "spin" && k) { spins[key].turning = true; sfx("star", key); }
  else if (t == "spun" && k) { auto& q = spins[key]; q.n = m["n"].i(); q.turning = false; logLine(m["s"].s); floats.push_back({std::to_string(q.n), key%WW*T+16., key/WW*T-4., 2}); stars(key%WW*T+16, key/WW*T+16, 10); sfx("gem", key); }
  else if (t == "wear") { if (Entity* e = who(m["id"].i())) e->wear = wearOf(m["wear"]); }
  else if (t == "bought") { string g; for (auto& [q, n] : m["got"].o) { if (!g.empty()) g += ", "; g += std::to_string(n.i())+" "+itemName(atoi(q.c_str())); } bought(); toast("You got: "+g); logLine("Bought from the store: "+g); sfx("buy"); stars(pl.x, pl.y-18, 16); }
  else if (t == "join") { others[m["p"]["id"].i()] = entity(m["p"]); logLine(m["p"]["name"].s+" entered the world"); sfx("door"); }
  else if (t == "leave") { auto i = others.find(m["id"].i()); if (i != others.end()) { logLine(i->second.name+" left"); others.erase(i); } }
  else if (t == "ps") { for (auto& e : m["l"].a) { if (e.a.size() != 2 || e.a[1].a.size() != 9) continue; auto i = others.find(e.a[0].i()); if (i == others.end()) continue; Entity& o = i->second; auto& s = e.a[1].a; o.tx = s[0].num(); o.ty = s[1].num(); o.vx = s[2].num(); o.vy = s[3].num(); o.face = s[4].yes(); o.ground = s[5].yes(); if (s[8].i() != o.seq) { o.seq = s[8].i(); o.act = s[6].s; o.at = o.act == "punch" ? .2 : 0; o.aim = s[7].num(); } } }
  else if (t == "flag") { auto i = others.find(m["id"].i()); if (i != others.end()) i->second.flag = m["flag"].s; }
  else if ((t == "tile" || t == "bg") && k) { int v = m["k"].i(), was = m["was"].i(); if (v && !hasItemId(v)) return; (t == "tile" ? tiles : walls)[key] = v; if (t == "tile") { if (v != ATM) atms.erase(key); if (!v) { gates.erase(key); tunes.erase(key); spins.erase(key); } } dmg.erase(key); if (was) { burst(key, was, t == "tile" ? 18 : 14); if (goldHand(m)) stars(key%WW*T+16, key/WW*T+16, 12); } else if (t == "tile") pop[key] = .14; sfx(was ? "break" : "place", key); }
  else if (t == "atm" && k) { setAtm(m); }
  else if (t == "xmas" && k) { double wx = key%WW*T+16, wy = key/WW*T+16; if (m["win"].yes()) { stars(wx, wy, 40); burst(key, XMAS_BLOCK, 28); floats.push_back({"YOU WIN! +50", wx, wy-16, 2.8}); sfx("buy"); } else { floats.push_back({"No Prize", wx, wy-12, 1.4}); sfx("no"); } }
  else if (t == "dmg" && k) { dmg[key] = {m["n"].i(), std::max(1, m["hp"].i()), 4}; burst(key, m["k"].i(), 5); if (goldHand(m)) stars(key%WW*T+16, key/WW*T+16, 5); sfx("hit", key, m["n"].num()/std::max(1, m["hp"].i())); }
  else if (t == "tree" && k) { setTree(m); dmg.erase(key); if (m["harvest"]) burst(key, m["harvest"].i(), 14); sfx(m["harvest"] ? "break" : "plant", key); }
  else if (t == "drop") setDrop(m["d"]);
  else if (t == "take") { auto i = drops.find(m["d"].i()); if (i == drops.end()) return; CDrop d = i->second; drops.erase(i); if (!m["by"]) return; int id = m["by"].i(); if (who(id)) fly.push_back({d, id, 0}); if (id == pl.id) { sfx(d.item == GEM ? "gem" : "pick"); if (d.item == GEM) gemPop = .22; else floats.push_back({"+"+std::to_string(d.n)+" "+itemName(d.item), d.x, d.y-14, 1.1}); } }
  else if (t == "inv") readInv(m);
  else if (t == "party") { fireworks(m["x"].num(), m["y"].num(), m["n"].i(1)); sfx("buy"); }
  else if (t == "quest") { const bool more = quest.stage == m["stage"].i() && m["have"].i() > quest.have; quest = {m["stage"].i(), std::max(1, m["need"].i(1)), m["have"].i(), m["item"].i(), m["done"].i(), more ? .5 : 0}; if (m["talk"].yes()) questTalk(m["won"].i(), m["paid"].yes()); }
  else if (t == "msg") { toast(m["s"].s); sfx(m["s"].s == "Trade complete!" ? "buy" : "no"); }
  else if (t == "chat") { Entity* o = who(m["id"].i()); if (o) o->say = {m["s"].s, std::min(8., 3.5+m["s"].s.size()*.05)}; logLine(m["s"].s, m["name"].s, o == &pl); sfx("chat"); }
}

static void report(bool now);
static void talkTo() { report(true); send(J::obj({{"t","ring"}, {"a","look"}})); }
static void fireworks(double x, double y, int n) { static const unsigned C[] = {0xff4c5c, 0xffd23c, 0x5cd8ff, 0x7cf05c, 0xf46cd0, 0xffffff, 0xb088ff, 0xff9838}; const int many = n > 2 ? 26 : n ? 6 : 1; for (int i = 0; i < many; i++) rockets.push_back({x+(rnd()-.5)*(n ? 300 : 500), y-(n ? 0 : 200), (rnd()-.5)*50, -270-rnd()*150, (n > 2 ? i*.17 : n ? i*.12 : 0)+rnd()*.1, .65+rnd()*.35, C[int(rnd()*8)%8], n > 2 || !n});
  if (n > 1) for (int i = 0; i < 160; i++) bits.push_back({x+(rnd()-.5)*340, y-150-rnd()*170, (rnd()-.5)*60, -60-rnd()*120, 1.1+rnd()*1.2, C[i%8], 2+i%2}); }
static void stepRockets(double dt) { std::vector<Rocket> live; for (auto& q : rockets) { if ((q.wait -= dt) > 0) { live.push_back(q); continue; } q.x += q.vx*dt; q.y += q.vy*dt; q.vy += 150*dt; bits.push_back({q.x+rnd()*2-1, q.y+3, rnd()*16-8, 20, .22+rnd()*.14, rnd() < .5 ? 0xffe890u : 0xff9838u, 2}); if ((q.fuse -= dt) > 0) { live.push_back(q); continue; }
    const int n = q.big ? 54 : 34; const double v = q.big ? 175 : 125; for (int i = 0; i < n; i++) { const double a = i*6.2832/n, k = i%3 ? 1 : .55; bits.push_back({q.x, q.y, cos(a)*v*k, sin(a)*v*k-90, .65+rnd()*.45, i%4 ? q.c : 0xffffffu, i%3 ? 3 : 2}); } stars(q.x, q.y, q.big ? 9 : 5); if (std::hypot(q.x-pl.x, q.y-pl.y) < 600) sfx("star"); } rockets = std::move(live); }

// ---------- movement and rules felt by the player ----------
constexpr double HW = 9, HH = 29, RUN = 152, JUMP = 408, GRAV = 1000, FALL = 440;
struct { bool left = false, right = false, up = false, fist = false, down = false; void clear() { *this = {}; } } keys, pads;
static bool placing() { return tool == ITEM && !isGear(held) && !isFish(held); }
static void act(const string& n, double t = 0, double aim = 0) { pl.act = n; pl.at = t; pl.aim = aim; pl.seq++; }
static bool solidBox(double x, double y) { for (int j = fdiv(y-HH); j <= fdiv(y-.01); j++) for (int i = fdiv(x-HW); i <= fdiv(x+HW-.01); i++) if (solid(at(i, j))) return true; return false; }
// a platform holds you only while you come down onto it
static bool onPlatform(double y0, double y1) { const int j = fdiv(y1); if (keys.down || y0 > j*T+.01 || y1 <= j*T) return false; for (int i = fdiv(pl.x-HW); i <= fdiv(pl.x+HW-.01); i++) if (isPlatform(at(i, j))) return true; return false; }
static void moveBy(double dx, double dy) { int n = std::max(1, int(std::ceil(std::max(std::fabs(dx), std::fabs(dy))))); double sx = dx/n, sy = dy/n; for (int i = 0; i < n; i++) { if (!solidBox(pl.x+sx, pl.y)) pl.x += sx; else { pl.vx = 0; sx = 0; }
  if (!solidBox(pl.x, pl.y+sy) && !(sy > 0 && (onPlatform(pl.y, pl.y+sy) || (puffy.t > 0 && !keys.down && pl.y <= puffy.y+.01 && pl.y+sy > puffy.y)))) pl.y += sy; else { if (sy > 0) { pl.y = std::round(pl.y); if (pl.air > .12 && pl.vy > 150) { pl.squash = .09; dust(4); sfx("land"); } pl.ground = true; } pl.vy = 0; sy = 0; } } }
static void setNoclip(bool on) { if (noclip == on) return; noclip = on; pl.vx = pl.vy = 0; if (!on) while (solidBox(pl.x, pl.y) && pl.y > HH) pl.y -= 4; toast(on ? "Noclip on: fly through anything" : "Noclip off"); }
static bool reach(int i, int j) { return std::hypot(i*T+16-pl.x, j*T+16-(pl.y-15)) < T*2.9; }
static void report(bool now) { char b[160]; snprintf(b, 160, "%.1f,%.1f,%.0f,%.0f,%d,%d,%s,%.0f,%d", pl.x, pl.y, pl.vx, pl.vy, pl.face, pl.ground, pl.act.c_str(), pl.aim, pl.seq); if (sentS != b && (now || sendT <= 0)) { sentS = b; sendT = .066; auto r1 = [](double v) { return std::round(v*10)/10; }; send(J::obj({{"t","p"}, {"s",J::list({r1(pl.x), r1(pl.y), std::round(pl.vx), std::round(pl.vy), int(pl.face), int(pl.ground), pl.act, std::round(pl.aim), pl.seq})}})); } }
static void useTile(int i, int j, bool place) {
  if (place && held == WORLD_CLEARER) { openWorldClearDialog(); return; }
  if (pl.cool > 0) return; pl.cool = held == DOOR_MOVER && place ? .4 : .2; if (itemLock(at(i, j)) && !owner.empty() && !mine) toast(worldName+" is owned by "+owner);
  double dx = i*T+16-pl.x, dy = j*T+16-(pl.y-14); if (std::fabs(dx) > 8) pl.face = dx > 0; act("punch", .2, std::clamp(-std::atan2(dy, std::max(10., std::fabs(dx)))*180/M_PI, -65., 65.));
  bool inside = i >= 0 && i < WW && j >= 0 && j < WH; int key = j*WW+i; if (place ? held != DOOR_MOVER && (!reach(i, j) || at(i, j)) : !at(i, j) && !(inside && (walls[key] || trees.count(key)))) sfx("swing"); if (pl.shiny()) sfx("star");
  if (reach(i, j)) { report(true); send(place ? J::obj({{"t","use"}, {"i",i}, {"j",j}, {"item",held}}) : J::obj({{"t","hit"}, {"i",i}, {"j",j}})); } }
static void swing(double x, double y) { const double dx = x-pl.x, dy = y-(pl.y-14); if (std::fabs(dx) > 8) pl.face = dx > 0; act("punch", .2, std::clamp(-std::atan2(dy, std::max(10., std::fabs(dx)))*180/M_PI, -65., 65.)); sfx("swing"); report(true); }
static void smack(int id) { if (pl.cool > 0) return; pl.cool = .24; const CMob& o = mobs.at(id); swing(o.x, o.y-(o.kind ? 5 : 14)); send(J::obj({{"t","smack"}, {"id",id}})); }
static int mobUnder(double x, double y) { for (auto& [id, o] : mobs) if (std::fabs(x-o.x) < 16 && y < o.y+4 && y > o.y-(o.kind ? 18 : 34) && std::hypot(o.x-pl.x, o.y-pl.y) < T*3) return id; return 0; }
static int mobAhead() { int best = 0; double far = 46; for (auto& [id, o] : mobs) { const double dx = (o.x-pl.x)*(pl.face ? 1 : -1); if (dx > -10 && dx < far && std::fabs(o.y-(o.kind ? 5 : 14)-(pl.y-14)) < 30) { far = dx; best = id; } } return best; }
static bool wetAt(double x, double y) { return at(fdiv(x), fdiv(y)) == WATER; }
// casts at the water, or pulls the line in when it is out
static void angle(int i, int j) { if (pl.cool > 0) return; pl.cool = .4; auto l = lines.find(pl.id); if (l == lines.end() && std::hypot(i*T+16-pl.x, j*T+16-(pl.y-15)) > T*5.6) return toast("That water is too far away"); if (l != lines.end()) { i = l->second.key%WW; j = l->second.key/WW; } swing(i*T+16, j*T+16); send(J::obj({{"t","cast"}, {"i",i}, {"j",j}})); }
static void die() { if (pl.dying) return; pl.dying = 1.5; act("death"); sfx("die"); }
static void stepAct(Entity& e, double dt) { e.t += dt; e.squash = std::max(0., e.squash-dt); if (!e.act.empty()) { e.at += dt; auto& a = rig::anim(e.act); if (e.at >= double(a.n)/a.fps+(e.act == "death" ? 1 : 0)) e.act.clear(); } }
static double S = 4; static int goal = 4, base = 0, zMin = 1, zMax = 9, safeL = 0, safeR = 0, safeB = 0;
static struct { int x = 0, y = 0, px = 0, py = 0, wheel = 0; double wheelF = 0; bool down = false, up = false, world = false, inside = true; R owner{}; } mouse;
static std::vector<std::pair<SDL_FingerID, SDL_Point>> fingers; static bool fingerWorld = false; static SDL_FingerID fingerWorldId = 0; static SDL_Point fingerWorldPos{0, 0};
static bool fingerIn(const R& r) { for (const auto& [id, p] : fingers) if (in(r, p.x, p.y)) return true; return false; }
static std::pair<double, double> toWorld(int x, int y) { return {x/S+camX, y/S+camY}; }
// pets trot or fly after their owner without a leash; rainbow pets emit a colorful trail
static void stepPet(Entity& e, double dt) {
  auto& p = e.pet; const int k = e.worn("pet"); if (!k) { p.on = false; return; } p.t += dt; const double hx = e.x-(e.face ? 24 : -24), dist = std::hypot(p.x-e.x, p.y-e.y);
  if (!p.on || dist > 200) { p = {}; p.on = true; p.x = hx; p.y = e.y; return; }
  const double dx = hx-p.x; const bool far = std::fabs(p.x-e.x) > 30 || (std::fabs(dx) > 6 && std::fabs(p.x-e.x) < 14); p.walk = far && std::fabs(dx) > 3;
  const auto* lw = luxWear(k); const bool fly = k == DRAGON || (lw && lw->flyPet);
  if (lw && lw->rainbowPet && (std::fabs(dx) > 1.5 || std::fabs(e.vx) > 8 || std::fabs(e.vy) > 8)) {
    if (int(p.t*28) != int((p.t-dt)*28)) { static const unsigned RB[6] = {0xff2828u,0xff9418u,0xffe828u,0x30dc48u,0x3898ffu,0xa448f0u};
      double tx = p.x - (p.right ? 10 : -10), ty = p.y - 10;
      for (int c = 0; c < 6; c++) bits.push_back({tx, ty+c*2.0, (p.right ? -18 : 18)+rnd()*8-4, rnd()*6-3, .55, RB[c], 2});
    }
  }
  if (fly) { p.x += dx*std::min(1., dt*4); p.y += (e.y-16+sin(p.t*3)*3-p.y)*std::min(1., dt*4); p.right = std::fabs(dx) > 4 ? dx > 0 : e.face; p.walk = true; return; }
  if (p.walk) { p.right = dx > 0; p.x += std::clamp(dx, -RUN*1.15*dt, RUN*1.15*dt); } else p.right = e.face;
  const auto blocked = [&](double y) { return solid(at(fdiv(p.x), fdiv(y-.01))) || solid(at(fdiv(p.x), fdiv(y-8))); };
  if (std::fabs(p.y-e.y) > 44 || dist > 62 || blocked(p.y)) { p.y += (e.y-p.y)*std::min(1., dt*9); if (dist > 62) p.x += (hx-p.x)*std::min(1., dt*6); p.vy = 0; return; }
  p.vy = std::min(FALL, p.vy+GRAV*dt); const double y = p.y+p.vy*dt; const int j = fdiv(y); if (y > j*T && p.y <= j*T+.5 && (solid(at(fdiv(p.x), j)) || isPlatform(at(fdiv(p.x), j)))) { p.y = j*T; p.vy = p.walk && k == SLIME ? -130 : 0; } else p.y = y; }
// standing on nothing at all: the cloud of a Cloud Ring holds them
static bool afloat(const Entity& e) { if (!e.ground || e.worn("ring") != CLOUD_RING) return false; for (int s : {-1, 0, 1}) { const int k = at(fdiv(e.x+s*(HW-.5)), fdiv(e.y+2)); if (solid(k) || isPlatform(k)) return false; } return true; }
static void step(double dt) {
  const bool wet = !noclip && wetAt(pl.x, pl.y-14), under = wet && wetAt(pl.x, pl.y-25);
  bool L = keys.left || pads.left, Rt = keys.right || pads.right, up = keys.up || pads.up, fist = keys.fist || pads.fist; int dir = int(Rt)-int(L); const bool dead = pl.act == "death" || pl.dying; double tv = dead ? 0 : dir*RUN*(wet ? .62 : 1)*(pl.worn("ring") == WIND_RING ? 1.33 : 1), ac = (pl.ground ? (dir ? 1500 : 1900) : 1150)*dt; pl.vx += std::clamp(tv-pl.vx, -ac, ac); if (std::fabs(pl.vx) < .5) pl.vx = 0; if (dir && !dead) { pl.face = dir > 0; if (pl.act == "wave") pl.act.clear(); }
  // up in front of a connected door walks through it instead of jumping
  static bool through = false; if (!up) through = false; else if (!pl.up && npcOn && !dead && std::fabs(pl.x-npc.x) < 34 && std::fabs(pl.y-npc.y) < 40) { through = true; talkTo(); } else if (!pl.up && pl.ground && !dead && !noclip) { const int i = fdiv(pl.x), j = fdiv(pl.y-15); auto g = gates.find(j*WW+i); if (at(i, j) == ENTRANCE && g != gates.end() && g->second.on) { through = true; report(true); send(J::obj({{"t","go"}, {"i",i}, {"j",j}})); } } if (through) { up = false; pl.want = 0; }
  // a jump still counts just after leaving a ledge or just before landing; letting go early makes it shorter
  pl.air = pl.ground ? 0 : pl.air+dt; pl.want -= dt; if (up && !noclip) pl.want = .1; if (wet) pl.want = 0; const bool fresh = up && !pl.up;
  if (!up) puffy.held = false; if (puffy.held) pl.want = 0; puffy.t = std::max(0., puffy.t-dt);
  if (fresh && !pl.ground && pl.air >= .09 && !dead && !wet && !noclip && pl.worn("ring") == CLOUD_RING && !puffy.used && (pl.dbl || !isWings(pl.worn("back")))) { puffy = {5, std::ceil(pl.y), true, true}; pl.vy = 0; pl.want = 0; pl.up = up; sfx("door"); for (int i = 0; i < 10; i++) bits.push_back({pl.x+rnd()*34-17, pl.y+2, rnd()*70-35, -rnd()*40, .4, i%2 ? 0xffffffu : 0xd8ecfcu, 3}); }
  if (up && !pl.up && !pl.ground && pl.air >= .09 && !pl.dbl && isWings(pl.worn("back")) && !dead) { pl.vy = -JUMP*.88; pl.dbl = pl.jumped = true; pl.want = 0; sfx("jump"); for (int i = 0; i < 8; i++) bits.push_back({pl.x+rnd()*24-12, pl.y-12, rnd()*80-40, 20+rnd()*60, .4, i%2 ? 0xffffffu : 0xcfe0f0u, 2}); } pl.up = up; if (pl.ground) pl.dbl = false;
  if (pl.want > 0 && pl.air < .09 && !pl.jumped && !dead) { pl.vy = -JUMP; pl.ground = false; pl.jumped = true; pl.want = 0; pl.air = 1; dust(3); sfx("jump"); if (pl.act == "wave") pl.act.clear(); }
  // in water: up swims, letting go sinks slowly, and at the surface a new press jumps out
  static bool wasWet = false; if (wet != wasWet) { wasWet = wet; if (std::fabs(pl.vy) > 90) { splash(pl.x, std::floor((pl.y-14)/T)*T+6, 12); sfx("splash"); } } pl.leap -= dt;
  if (wet && up && !under && !dead && pl.leap <= 0 && (fresh || pl.ground || (dir && solidBox(pl.x+dir*2, pl.y)))) { pl.vy = -335; pl.leap = .3; pl.jumped = true; pl.ground = false; sfx("jump"); }
  if (wet && pl.leap <= 0) { const double to = dead ? 30 : up ? under ? -135 : std::clamp((fdiv(pl.y-14)*T+25-pl.y)*6, -60., 60.) : keys.down ? 175 : 60; pl.vy += std::clamp(to-pl.vy, -1100*dt, 1100*dt); pl.jumped = false; pl.air = 1; }
  else { if (!up && pl.vy < -150 && pl.leap <= 0) pl.vy += 1700*dt; pl.vy = std::min(FALL, pl.vy+GRAV*dt); } if (pl.vy >= 0) pl.jumped = false;
  if (noclip && !dead) { const double v = RUN*1.8; pl.vx = dir*v; pl.vy = (int(keys.down)-int(up))*v; pl.x = std::clamp(pl.x+pl.vx*dt, HW, WW*T-HW); pl.y = std::clamp(pl.y+pl.vy*dt, double(HH), double(WH*T)); pl.ground = true; pl.jumped = false; pl.squash = 0; pl.safe = .5; }
  bool was = pl.ground; if (!noclip || dead) pl.ground = false, moveBy(pl.vx*dt, pl.vy*dt); if (pl.ground && !afloat(pl)) puffy.used = false, puffy.t = 0; if (was && !pl.ground && pl.vy > 0 && pl.vy < 30 && solidBox(pl.x, pl.y+1)) pl.ground = true; pl.cool -= dt; stepAct(pl, dt);
  if (!dead) { static bool pressed = false; const bool rod = pl.worn("hand") == ROD, out = lines.count(pl.id), first = !pressed; pressed = fist || mouse.world || fingerWorld;
    if (fist && pl.cool <= 0) { const int foe = mobAhead(); int fi = -1, fj = 0; if (rod && !out && !wet) for (int d = 1; d < 5 && fi < 0; d++) for (int e = 0; e < 4 && fi < 0; e++) if (const int i = fdiv(pl.x)+(pl.face ? d : -d), j = fdiv(pl.y-15)+e; at(i, j) == WATER) { fi = i; fj = j; } if (foe) smack(foe); else if (rod && (out || fi >= 0)) { if (first) angle(fi, fj); } else useTile(fdiv(pl.x)+(pl.face ? 1 : -1), fdiv(pl.y-15), false); }
    if ((mouse.world || fingerWorld) && tool != WRENCH) { const int wx = mouse.world ? mouse.x : fingerWorldPos.x, wy = mouse.world ? mouse.y : fingerWorldPos.y; auto [x, y] = toWorld(wx, wy); int i = fdiv(x), j = fdiv(y); if (const int foe = mobUnder(x, y)) smack(foe); else if (rod && !placing() && (out || at(i, j) == WATER)) { if (first) angle(i, j); } else if (!placing() || reach(i, j) || held == WORLD_CLEARER) useTile(i, j, placing()); } }
  if (pl.dying && (pl.dying -= dt) <= 0) { pl.dying = 0; pl.act.clear(); pl.x = spawnX*T+16; pl.y = (spawnY+1)*T; pl.vx = pl.vy = 0; pl.hp = 4; pl.breath = 1; pl.safe = 2; sfx("door"); stars(pl.x, pl.y-16, 8); }
  pl.safe -= dt; if ((pl.heal -= dt) <= 0) { pl.heal = 4; pl.hp = std::min(4, pl.hp+1); }
  if (!pl.dying && pl.safe <= 0) { auto La = [](double x, double y) { return at(fdiv(x), fdiv(y)) == LAVA; }; double X = pl.x, Y = pl.y; bool l = La(X-HW-1.5, Y-4) || La(X-HW-1.5, Y-HH+3), r = La(X+HW+1.5, Y-4) || La(X+HW+1.5, Y-HH+3), f = La(X-HW+1, Y+1.5) || La(X+HW-1, Y+1.5), u = La(X, Y-HH-1.5);
    if (l || r || f || u) { pl.safe = .45; pl.heal = 4; pl.vy = u ? 120 : -300; pl.vx = l ? 190 : r ? -190 : pl.vx ? pl.vx : pl.face ? 60 : -60; pl.ground = false; pl.jumped = true; pl.air = 1; sfx("burn"); static const unsigned C[] = {0xffd040,0xf06414,0xa01c08}; for (int i = 0; i < 12; i++) bits.push_back({X+rnd()*16-8, Y-rnd()*20, rnd()*120-60, -60-rnd()*120, .5, C[i%3], 2}); if (--pl.hp <= 0) die(); else act("hurt"); } }
  if (!pl.dying && pl.safe <= 0 && !pl.hidden) for (auto& [id, o] : mobs) if (std::fabs(o.x-pl.x) < (o.kind ? 16 : 15) && o.y > pl.y-HH && o.y-(o.kind ? 9 : 27) < pl.y) { pl.safe = 1; pl.heal = 5; pl.vx = pl.x < o.x ? -210 : 210; pl.vy = -210; pl.ground = false; pl.jumped = true; pl.air = 1; sfx("hit"); for (int i = 0; i < 9; i++) bits.push_back({pl.x+rnd()*14-7, pl.y-rnd()*26, rnd()*140-70, -40-rnd()*110, .4, i%2 ? 0xf83c54u : 0xb01c34u, 2}); if (--pl.hp <= 0) die(); else act("hurt"); break; }
  // only the bottom of deep water is dangerous: three blocks of water above the head use up the air in ten seconds
  { bool deep = under; for (int n = 1; n < 4; n++) deep &= wetAt(pl.x, pl.y-25-n*T); pl.breath = std::clamp(pl.breath+dt*(deep ? -.1 : under ? .15 : .8), 0., 1.); static double puff = 0; if (under && (puff -= dt) <= 0) { puff = deep ? .35 : .8; sparks.push_back({pl.x+(pl.face ? 6 : -6), pl.y-24, 0, -26, 0, .9, 3}); }
    if (pl.breath > 0) pl.choke = .4; else if (!pl.dying && (pl.choke -= dt) <= 0) { pl.choke = 1; pl.heal = 5; sfx("hit"); if (--pl.hp <= 0) { toast("You drowned"); die(); } else act("hurt"); } }
  for (auto& b : booms) if (!b.felt) { b.felt = true; if (!pl.dying && !pl.hidden && !noclip && std::hypot(pl.x-b.x, pl.y-14-b.y) < (b.r+.6)*T) { pl.vx = pl.x < b.x ? -240 : 240; pl.vy = -300; pl.ground = false; pl.jumped = true; pl.air = 1; pl.safe = .8; pl.heal = 5; if (--pl.hp <= 0) die(); else act("hurt"); } }
  // spikes, saws and fire hurt on contact; death spikes do not give a second chance
  if (!pl.dying && pl.safe <= 0 && !noclip) { static const int DEATH = SHEET_SETS[13].items[0]; const int feet = at(fdiv(pl.x), fdiv(pl.y-5)), hd = at(fdiv(pl.x), fdiv(pl.y-24)); const bool death = feet == DEATH || hd == DEATH;
    if (sheetHurt(feet) || sheetHurt(hd)) { pl.safe = .8; pl.heal = 5; const bool below = sheetHurt(feet); pl.vy = below ? -300 : 120; pl.vx = pl.vx ? -pl.vx*.8 : pl.face ? -90 : 90; pl.ground = false; pl.jumped = true; pl.air = 1; sfx("hit"); for (int i = 0; i < 12; i++) bits.push_back({pl.x+rnd()*14-7, pl.y-rnd()*26, rnd()*140-70, -40-rnd()*110, .45, i%2 ? 0xf83c54u : 0xffb040u, 2}); if (death) pl.hp = 1; if (--pl.hp <= 0) die(); else act("hurt"); } }
  if (!pl.dying && !noclip) { const int on = at(fdiv(pl.x), fdiv(pl.y+2)), in = at(fdiv(pl.x), fdiv(pl.y-10));
    if (pl.ground && sheetBounce(on)) { pl.vy = -640; pl.ground = false; pl.jumped = false; pl.air = 1; pl.squash = .09; pl.leap = .3; sfx("jump"); dust(5); pop[fdiv(pl.y+2)*WW+fdiv(pl.x)] = .14; }
    if (pl.ground && sheetPush(on)) moveBy(74*dt, 0);
    if (sheetLift(in)) { pl.vy += std::clamp((keys.down ? 90. : -170.)-pl.vy, -2200*dt, 2200*dt); pl.air = 1; pl.jumped = false; if (rnd() < dt*14) sparks.push_back({pl.x+rnd()*20-10, pl.y-rnd()*10, 0, -60, 0, .5, 1}); } }
  sendT -= dt; report(false);
  for (auto& [id, o] : mobs) { o.t += dt; o.hurt -= dt; const double e = std::hypot(o.tx-o.x, o.ty-o.y) > 120 ? 1 : std::min(1., dt*10); o.x += (o.tx-o.x)*e; o.y += (o.ty-o.y)*e; } for (auto& q : lines) q.second.t += dt;
  stepRockets(dt); quest.glow = std::max(0., quest.glow-dt); if (npcOn) { npc.face = pl.x > npc.x; stepAct(npc, dt); static double idle = 3, show = 4; if ((idle -= dt) <= 0) { idle = 5+rnd()*4; npc.act = "wave"; npc.at = 0; } if ((show -= dt) <= 0) { show = 2.5+rnd()*4; fireworks(npc.x+(rnd()-.5)*700, npc.y-330, 0); } if (std::hypot(pl.x-npc.x, pl.y-npc.y) < 7*T && npc.say.t <= 0 && idle > 4.9) npc.say = {quest.stage ? "How are my five acts going?" : "Step right up! Five acts, one ring!", 3.5}; if (npc.say.t > 0) npc.say.t -= dt; }
  auto sparkle = [&](Entity& e) { if ((e.shiny() || e.worn("ring")) && (e.tw -= dt) <= 0) { e.tw = .25+rnd()*.4; sparks.push_back({e.x+(e.face ? 1 : -1)*(9+rnd()*10), e.y-14-rnd()*13, 0, -9, 0, .55, rnd() < .4 ? 1 : 2}); } if (e.say.t > 0) e.say.t -= dt; }; sparkle(pl);
  for (auto& [id, o] : others) { stepAct(o, dt); sparkle(o); double e = std::hypot(o.tx-o.x, o.ty-o.y) > 120 ? 1 : std::min(1., dt*14); o.x += (o.tx-o.x)*e; o.y += (o.ty-o.y)*e; }
  stepPet(pl, dt); for (auto& o : others) stepPet(o.second, dt); for (auto& q : spins) if (q.second.turning) q.second.t += dt;
  { int n = 0; double best = 1e9, start = 0; for (auto& [key, q] : tunes) { const double d = std::hypot(key%WW*T+16-pl.x, key/WW*T+16-pl.y+14); if (d < best) { best = d; n = q.n; start = q.at; } } const double v = .16*std::clamp(1-(best-5*T)/(9*T), 0., 1.); snd.music(v > 0 ? n : 0, secs()-start, v); }
  auto age = [dt](auto& m, auto f) { for (auto i = m.begin(); i != m.end();) if ((f(i->second) -= dt) <= 0) i = m.erase(i); else ++i; }; age(pop, [](double& t) -> double& { return t; }); age(cooking, [](double& t) -> double& { return t; }); age(dmg, [](Crack& c) -> double& { return c.t; });
  for (auto& f : floats) { f.t -= dt; f.y -= 22*dt; } std::erase_if(floats, [](auto& f) { return f.t <= 0; }); for (auto& b : bits) { b.t -= dt; b.vy += 500*dt; b.x += b.vx*dt; b.y += b.vy*dt; } std::erase_if(bits, [](auto& b) { return b.t <= 0; });
  for (auto& [id, d] : drops) { d.t += dt; if (d.cy < d.y) { d.vy += 600*dt; d.cy = std::min(d.y, d.cy+d.vy*dt); } else { d.cy = d.y; d.vy = 0; } }
  for (auto& b : booms) b.t += dt; std::erase_if(booms, [](auto& b) { return b.t >= .34; });
  for (auto& s : sparks) { s.t += dt; s.vy += (s.z < 2 && s.vx ? 190 : 0)*dt; s.x += s.vx*dt; s.y += s.vy*dt; s.vx *= 1-1.5*dt; } std::erase_if(sparks, [](auto& s) { return s.t >= s.l; }); for (auto& f : fly) f.t += dt*5; std::erase_if(fly, [](auto& f) { return f.t >= 1; });
}

// ---------- drawing the world, one art pixel at a time, into a small texture ----------
static void view() { int w = int(std::ceil(VW/S)), h = int(std::ceil(VH/S)); if (w == W && h == H && low) return; double ox = camX+W/2., oy = camY+H*.6; W = w; H = h; if (low) SDL_DestroyTexture(low); low = SDL_CreateTexture(G.r, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_TARGET, W, H); SDL_SetTextureBlendMode(low, SDL_BLENDMODE_NONE); camX = ox-W/2.; camY = oy-H*.6; }
static void setZoom(double z) { goal = std::clamp(int(std::round(z)), zMin, zMax); }
static void resize() {
  SDL_GetRendererOutputSize(G.r, &VW, &VH);
#if defined(__APPLE__) && TARGET_OS_IPHONE
  underlands_ios_safe_area(win, &safeL, &safeR, nullptr, &safeB);
  safeL = std::max(0, safeL); safeR = std::max(0, safeR); safeB = std::max(0, safeB);
#endif
  G.P = std::clamp(int(std::round(std::min(VW/410., VH/250.))), 1, 8); double ratio = base ? double(goal)/base : 1; base = std::max(1, int(std::round(std::min(VW/240., VH/265.)))); zMin = std::max({1, int(std::ceil(std::max(double(VW)/(WW*T), double(VH)/(WH*T)))), int(std::round(base*.4))}); zMax = std::max(zMin+3, int(std::round(base*2.5))); setZoom(base*ratio); S = goal; view();
}
static rig::Pose poseNow(const Entity& e) {
  using namespace rig; auto fr = [](const char* n, double t, bool loop = false) -> const Frame& { auto& a = anim(n); int i = std::max(0, int(t*a.fps)); return a.f[loop ? i%a.n : std::min(i, a.n-1)]; }; Pose p{}; auto put = [&](const Frame& f) { static_cast<Frame&>(p) = f; };
  if (!e.act.empty() && e.act != "punch") { put(fr(e.act.c_str(), e.at)); return p; }
  const Frame* J = anim("jump").f; const bool still = e.ground && std::fabs(e.vx) <= 14; if (!e.ground && wetAt(e.x, e.y-14)) put(fr("run", e.t*.8, true)); else if (!e.ground) { put(J[e.vy < -200 ? 4 : e.vy < 90 ? 6 : 9]); p.clear(ROOT); } else if (e.squash > 0) put(J[11]); else put(still ? fr("idle", e.t, true) : fr("run", e.t*1.7, true));
  if (e.act == "punch") { const Frame& q = fr("punch", e.at); if (still) put(q); else { p.copy(ARM_R, q, ARM_R); p.copy(FOREARM_R, q, FOREARM_R); p.mouth = q.mouth; } if (q.r[ARM_R] > 40) p.r[ARM_R] += e.aim;
    // with a tool, the front hand does the work and the wrist chops
    if (e.worn("hand")) { p.carry = false; double a = p.r[ARM_R]; p.clear(ARM_L); p.r[ARM_L] = std::max(-40., a); p.copy(FOREARM_L, q, FOREARM_R); p.clear(HAND_L); p.r[HAND_L] = e.at < .3 ? 35 : e.at < .5 ? -60 : 0; if (e.ground) { const Frame& b = still ? fr("idle", e.t, true) : fr("run", e.t*1.7, true); p.copy(ARM_R, b, ARM_R); p.copy(FOREARM_R, b, FOREARM_R); } else { p.clear(ARM_R); p.clear(FOREARM_R); } } }
  return p; }
static rig::Wear wearNow(const Entity& e) {
  rig::Wear w;
  if (int k = e.worn("hand")) { if (auto* l = luxWear(k)) w.hand = l->partA; else w.hand = k == ROD ? "rod" : k == DIAMOND_SWORD ? "sword" : k == XMAS_PICKAXE ? "frostpick" : "pickaxe"; }
  if (int k = e.worn("hair")) {
    static const std::map<int, const char*> H = {
      {227,"hair_blonde"},{228,"hair_red"},{229,"hair_black"},{230,"hair_brown"},{231,"hair_sakura"},{232,"hair_frost"},
      {233,"hair_curtains"},{234,"hair_cyberbob"},{235,"hair_ponytail"},{236,"hair_twintail"},{237,"hair_afro"},
      {238,"hair_pomp"},{239,"hair_shag"},{240,"hair_mohawk"}
    };
    if (auto* l = luxWear(k)) w.hair = l->partA;
    else if (auto i = H.find(k); i != H.end()) w.hair = i->second;
  }
  if (int k = e.worn("head")) {
    static const std::map<int, const char*> HD = {
      {CROWN,"crown"},{204,"cap"},{211,"pirate"},{241,"ninja_band"},{242,"wizard_hat"},{243,"samurai"},
      {244,"cat_beanie"},{245,"viking"},{246,"cowboy"},{247,"halo"},{248,"horns"}
    };
    if (auto* l = luxWear(k)) w.head = l->partA;
    else if (auto i = HD.find(k); i != HD.end()) w.head = i->second;
  }
  if (int k = e.worn("face")) { if (auto* l = luxWear(k)) w.face = l->partA; else w.face = k == 212 ? "visor" : k == 275 ? "ninja_mask" : k == 276 ? "monocle" : k == 277 ? "heart_glasses" : "shades"; }
  if (int k = e.worn("back")) {
    static const std::map<int, const char*> CP = {{213,"cape"},{249,"cape_crimson"},{250,"cape_shadow"},{251,"cape_frost"},{252,"cape_phoenix"},{253,"cape_sakura"},{254,"cape_starlight"}};
    static const std::map<int, std::pair<const char*, const char*>> WG = {
      {WINGS,{"wing_far","wing_near"}},{GOLD_WINGS,{"goldwing_far","goldwing_near"}},{DEVIL_WINGS,{"devilwing_far","devilwing_near"}},
      {255,{"jetwing_far","jetwing_near"}},{256,{"bflywing_far","bflywing_near"}},{257,{"shadwing_far","shadwing_near"}},{258,{"fairywing_far","fairywing_near"}}
    };
    if (auto* l = luxWear(k)) { if (l->wing) { w.wingFar = l->partA; w.wingNear = l->partB; } else w.back = l->partA; }
    else if (auto i = CP.find(k); i != CP.end()) w.back = i->second;
    else if (auto j = WG.find(k); j != WG.end()) { w.wingFar = j->second.first; w.wingNear = j->second.second; }
  }
  if (int k = e.worn("shirt")) {
    struct Sh { int tint; const char* chest; };
    static const std::map<int, Sh> SH = {
      {206,{1,nullptr}},{207,{2,nullptr}},{214,{5,"hoodie"}},{GOLD_ARMOR,{6,"armor"}},
      {259,{9,"jacket_black"}},{260,{10,"varsity_red"}},{261,{11,"cyber_suit"}},{262,{12,"ninja_gi"}},
      {263,{13,"knight_armor"}},{264,{14,"demon_armor"}},{265,{15,"wizard_robe"}},{266,{16,"kimono_sakura"}},
      {267,{17,"mint_sweater"}},{268,{18,"emerald_tunic"}}
    };
    if (auto* l = luxWear(k)) { w.shirt = l->tint; w.chest = l->partA; }
    else if (auto i = SH.find(k); i != SH.end()) { w.shirt = i->second.tint; w.chest = i->second.chest; }
  }
  if (int k = e.worn("pants")) { if (auto* l = luxWear(k)) w.pants = l->tint; else w.pants = k == 216 ? 7 : k == 269 ? 9 : k == 270 ? 12 : k == 271 ? 13 : 3; }
  if (int k = e.worn("feet"))  { if (auto* l = luxWear(k)) w.feet  = l->tint; else w.feet  = k == 217 ? 8 : k == 272 ? 11 : k == 273 ? 14 : k == 274 ? 13 : 4; }
  return w;
}
constexpr int BW = 80, BH = 72;
static std::vector<rig::M> drawPerson(const Entity& e, int cx, int cy) { static unsigned char buf[BW*BH*4]; memset(buf, 0, sizeof buf); auto p = poseNow(e); p.wear = wearNow(e); if (p.wear.wingNear) p.flap = e.ground ? sin(e.t*2.2)*5 : sin(e.t*17)*24; else if (p.wear.back) p.flap = sin(e.t*2.4)*2-14-std::min(20., std::fabs(e.vx)*.13)-(e.ground ? 0 : std::clamp(e.vy*.05, -4., 14.)); auto m = rig::render(p, buf, BW, BH, 40.5, 60, e.face);
  SDL_Texture* t = SDL_CreateTexture(G.r, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, BW, BH); if (!t) return m; SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND); SDL_UpdateTexture(t, nullptr, buf, BW*4); if (e.hidden) SDL_SetTextureAlphaMod(t, 110); R d{int(std::round(e.x))-cx-40, int(std::round(e.y))-cy-60, BW, BH}; SDL_RenderCopy(G.r, t, nullptr, &d); SDL_RenderFlush(G.r); SDL_DestroyTexture(t); return m; }
// bold pixel letters for name tags
static const char* const* tagGlyph(char c) { static const std::map<char, std::vector<const char*>> F = {
  {'G',{".####","##...","##...","##.##","##.##","##.##",".####"}},{'u',{".....",".....","##.##","##.##","##.##","##.##",".####"}},{'e',{".....",".....",".###.","##.##","#####","##...",".####"}},{'s',{"....","....",".###","##..","####","..##","###."}},{'t',{".##.",".##.","####",".##.",".##.",".##.","..##"}},
  {'0',{".###.","##.##","##.##","##.##","##.##","##.##",".###."}},{'1',{".##","###",".##",".##",".##",".##",".##"}},{'2',{"####.","...##","...##",".###.","##...","##...","#####"}},{'3',{"####.","...##","...##",".###.","...##","...##","####."}},{'4',{"##.##","##.##","##.##","#####","...##","...##","...##"}},
  {'5',{"#####","##...","####.","...##","...##","...##","####."}},{'6',{".###.","##...","##...","####.","##.##","##.##",".###."}},{'7',{"#####","...##","...##","..##.","..##.",".##..",".##.."}},{'8',{".###.","##.##","##.##",".###.","##.##","##.##",".###."}},{'9',{".###.","##.##","##.##",".####","...##","...##",".###."}}}; auto i = F.find(c); return i == F.end() ? nullptr : i->second.data(); }
static int headTop(const Entity& e) { int h = e.worn("head"), r = e.worn("hair"); int t = h == 242 ? 59 : (h == CROWN || h == 243 || h == 245 || h == 247) ? 56 : (h == 211 || h == 244 || h == 246 || h == 248) ? 55 : h ? 50 : 47; if (auto* l = luxWear(h)) t = std::max(t, l->headTop); int rt = r == 240 ? 55 : (r >= 227 && r <= 229) || r == 237 || r == 238 ? 52 : r ? 49 : 47; if (auto* l = luxWear(r)) rt = std::max(rt, l->headTop); return std::max(t, rt); }
// Growtopia-style crisp username + bordered flag badge, scaled cleanly with zoom and HUD density
static int tagScale() { const int P = G.P; return std::clamp(int(std::lround(double(P)*S/std::max(1, base))), std::max(2, P*2/3), P+2); }
static R tagBounds(const Entity& e) {
  const int f = tagScale(); const R& g = G.get(e.mod ? "flag_mod" : "flag_"+e.flag);
  const int k = std::max(1, int(std::lround(9.5*f/std::max(1, g.h)))), fw = g.w*k, fh = g.h*k, b = std::max(1, f/2);
  const int w = std::max(0, Gfx::width(e.name, f)-(f+1)/2), tagH = std::max(9*f, fh+2*b)+2, totW = b+fw+3*f+w+b;
  const int topY = int((e.y-camY-headTop(e)+10)*S)-tagH-std::max(4, f);
  return {int((e.x-camX)*S)-totW/2, topY, totW, tagH};
}
static void drawTag(const Entity& e) {
  const int f = tagScale(); const R& g = G.get(e.mod ? "flag_mod" : "flag_"+e.flag);
  const int k = std::max(1, int(std::lround(9.5*f/std::max(1, g.h)))), fw = g.w*k, fh = g.h*k, b = std::max(1, f/2);
  const R tb = tagBounds(e); const int a = e.hidden ? 130 : 255, fx = tb.x+b, fy = tb.y+(tb.h-fh)/2, ty = tb.y+(tb.h-7*f)/2;
  const bool isOwner = !owner.empty() && ((&e == &pl && mine) || (&e != &pl && e.name == owner));
  const bool hasAccess = (&e == &pl && !mine && can) || std::any_of(friendsL.begin(), friendsL.end(), [&](const J& q) { return !q["name"].s.empty() && q["name"].s == e.name; });
  const unsigned nc = e.mod ? 0x6ee8ff : isOwner ? 0x5eff4c : hasAccess ? 0xb4ff78 : 0xffffff;
  G.fill(fx-b, fy, fw+2*b, fh+b, 0x181226, a); G.fill(fx, fy-b, fw, fh+3*b, 0x181226, a);
  G.alpha(a); G.draw(g, fx, fy, fw, fh); G.alpha(255);
  G.text(e.name, fx+fw+3*f, ty, f, nc, 0x181226, a);
}
static bool seeThrough(int k) { return k == GLASS || k == LOCK || k == PLATINUM || k == ATM || k == SUGARCANE || k == CHANDELIER || k == ROULETTE || k == MUSICBOX || k == CRYSTAL || (k > 320 && k < 326) || (k > 340 && k < 346) || (k > 350 && k < 356) || (k > 357 && k < 361) || (k > 365 && k < 371) || k == 372 || k == 358 || k == 373 || k == 375 || sheetThin(k); }
// soft blocks join up: which sides (and inner corners) of a tile touch air
static bool isFull(int i, int j) { int k = at(i, j); return solid(k) && k != GLASS && !seeThrough(k); }
static bool isWall(int i, int j) { return isFull(i, j) || i<0 || i>=WW || j>=WH || (j>=0 && walls[j*WW+i]); }
template <class F> static int sides(int i, int j, F f) { bool u = !f(i,j-1), r = !f(i+1,j), d = !f(i,j+1), l = !f(i-1,j); return u|r<<1|d<<2|l<<3|(!u&&!l&&!f(i-1,j-1))<<4|(!u&&!r&&!f(i+1,j-1))<<5|(!d&&!r&&!f(i+1,j+1))<<6|(!d&&!l&&!f(i-1,j+1))<<7; }
static const R& edgeOf(int k, int m, int v) { static std::vector<R> c((BLOCK+SEED+1)*256*4, R{0,0,-1,0}); static const R none{0,0,0,0}; if (k < 0 || k > BLOCK+SEED) return none; R& r = c[(k*256+m)*4+v]; if (r.w < 0) { string img = itemImg(k); r = img.empty() ? R{0,0,0,0} : G.get("e_"+img+"_"+std::to_string(m)+"_"+std::to_string(v)); } return r; }
static bool joins(int k) { return k && edgeOf(k, 0, 0).w > 0; }
static R gearFit(const R& s, int box) { double z = std::min(1., double(box)/std::max(s.w, s.h)); return {0, 0, int(std::round(s.w*z)), int(std::round(s.h*z))}; }
// blocks with a picture that moves; a gleam passes over the others every few seconds
struct Reel { std::vector<R> f; int kind = 0; };
static const R* movingSpr(int k, int i, int j, double now) {
  static std::unordered_map<int, Reel> all; auto it = all.find(k); if (it == all.end()) { Reel r; const string img = itemImg(k); for (auto& m : MOVING) if (img == m.img) { r.kind = m.kind; for (int n = 0; n < 8; n++) r.f.push_back(G.get("a_"+img+"_"+std::to_string(n))); if (!r.f[0].w) r.f.clear(); } it = all.emplace(k, r).first; }
  const Reel& r = it->second; if (r.f.empty()) return nullptr; if (!r.kind) return &r.f[(int(now*9)+i*3+j*5)%8]; const double t = std::fmod(now*14+400-(i+j)*3, 70.); return t < 8 && t >= 0 ? &r.f[int(t)] : nullptr; }
static const R& itemSpr(int n) { return n == GEM ? G.get("gem_5") : G.get(isGear(n) ? "gear_"+std::to_string(n) : isSeed(n) ? "seed_"+std::to_string(n-SEED) : "t_"+itemImg(n)); }
static void drawDrop(const CDrop& d, double x, double y) { string n = d.item == GEM ? d.n >= 25 ? "gem_25" : d.n >= 10 ? "gem_10" : d.n >= 5 ? "gem_5" : "gem_1" : isGear(d.item) ? "gear_"+std::to_string(d.item) : isSeed(d.item) ? "seed_"+std::to_string(d.item-SEED) : "t_"+itemImg(d.item);
  const R& b = G.get("drop_"+n); if (b.w) { G.draw(b, int(std::round(x-b.w/2.)), int(std::round(y-b.h/2.)), b.w, b.h); return; } const R& s = G.get(n); R f = gearFit(s, 16); G.draw(s, int(std::round(x-f.w/2.)), int(std::round(y-f.h/2.)), f.w, f.h); }
static void drawNum(int n, int x, int y) { const string s = std::to_string(n); int w = -1; for (char c : s) w += int(strlen(tagGlyph(c)[0]))+1; x -= w/2; G.col(0xffffff); for (char c : s) { auto g = tagGlyph(c); const int gw = int(strlen(g[0])); for (int j = 0; j < 7; j++) for (int i = 0; i < gw; i++) if (g[j][i] == '#') { R d{x+i, y+j, 1, 1}; SDL_RenderFillRect(G.r, &d); } x += gw+1; } }
static void drawPet(const Entity& e, int cx, int cy) {
  const auto& p = e.pet; const int k = e.worn("pet"); if (!k || !p.on) return; const auto* lw = luxWear(k); const bool fly = k == DRAGON || (lw && lw->flyPet);
  const R& s = G.get("pet_"+std::to_string(k)+"_"+(p.walk ? std::to_string(int(p.t*(fly ? 5 : 9))%2) : "0")); if (!s.w) return;
  const int x = int(std::round(p.x))-cx, y = int(std::round(p.y))-cy;
  if (p.right) G.draw(s, x-s.w/2, y-s.h, s.w, s.h); else G.flip(s, x-s.w/2, y-s.h); }
// ---------- a sunny day: every layer moves less the further away it is ----------
static SDL_Texture* skyTex = nullptr; static std::unordered_map<string, R> skySpr; static bool worldsOpen = false;
static bool loadSky(const string& dir) { SDL_Surface* q = SDL_LoadBMP((dir+"sky.bmp").c_str()); string t; if (!q || !readFile(dir+"sky.txt", t)) return false; skyTex = SDL_CreateTextureFromSurface(G.r, q); SDL_FreeSurface(q); if (!skyTex) return false; SDL_SetTextureBlendMode(skyTex, SDL_BLENDMODE_BLEND);
  for (size_t i = 0; i < t.size();) { size_t e = std::min(t.find('\n', i), t.size()); char n[64]; R r; if (sscanf(t.substr(i, e-i).c_str(), "%63s %d %d %d %d", n, &r.x, &r.y, &r.w, &r.h) == 5) skySpr[n] = r; i = e+1; } return !skySpr.empty(); }
static void drawSkySpr(const R& s, int x, int y, int k = 1) { R d{x, y, s.w*k, s.h*k}; SDL_RenderCopy(G.r, skyTex, &s, &d); }
static void drawSky(int cx, int cy, double now) {
  auto mixc = [](unsigned a, unsigned b, double q) { unsigned r = 0; for (int k = 0; k < 24; k += 8) r |= unsigned((a>>k&255)+(double(b>>k&255)-(a>>k&255))*q)<<k; return r; }; const int bands = 14; for (int i = 0; i < bands; i++) { const double q = double(i)/(bands-1); G.fill(0, H*i/bands, W, H/bands+1, q < .6 ? mixc(0x2f9cf0, 0x7cccfc, q/.6) : mixc(0x7cccfc, 0xdcf6ff, (q-.6)/.4)); }
  const double gy = GY*T-cy, mid = H*.6; auto level = [&](double f, double below) { return int(std::round(mid+(gy-mid)*f+below)); };
  { const R& s = skySpr["sky_sun"]; drawSkySpr(s, W*3/4-s.w/2, std::max(2, H/9)-10+int((gy-mid)*.04)); }
  for (int i = 0; i < 7; i++) { const R& s = skySpr["sky_cloud"+std::to_string(i%3)]; const double f = .05+.03*(i%3), span = W+180, x = std::fmod(std::fmod(i*173.+now*(2+i%3)-cx*f, span)+span, span)-130; drawSkySpr(s, int(x), int(H*(.04+.075*((i*3)%5)))+int((gy-mid)*f)); }
  auto isles = [&] { for (int i = 0; i < 3; i++) { const R& s = skySpr["sky_isle"+std::to_string(i%2)]; const double f = .13+.03*(i%2), span = W+420, x = std::fmod(std::fmod(i*411.+120-cx*f, span)+span, span)-150; drawSkySpr(s, int(x), int(H*(.24+.13*(i%2))+(gy-mid)*f+std::sin(now*.6+i*2)*3)); } };
  auto layer = [&](const char* n, double f, int bottom) { const R& s = skySpr[n]; if (!s.w) return; const double o = std::fmod(std::fmod(cx*f, s.w)+s.w, s.w); for (int x = -int(o); x < W; x += s.w) drawSkySpr(s, x, bottom-s.h); };
  layer("sky_far", .1, level(.22, 62)); isles(); layer("sky_near", .2, level(.36, 52)); layer("sky_hill", .34, level(.52, 62)); const int b = level(.72, 82); layer("sky_wood", .55, b); if (b < H) G.fill(0, std::max(0, b), W, H-std::max(0, b), 0x143c38); }
static void drawWorld() {
  SDL_SetRenderTarget(G.r, low); const double now = secs(); static double seen = now; quake = std::max(0., quake-(now-seen)); seen = now; const int cx = int(std::round(camX+sin(now*71)*quake*9)), cy = int(std::round(camY+cos(now*83)*quake*9));
  drawSky(cx, cy, now);
  std::vector<std::pair<int,int>> lamps; const int i0 = std::max(0, fdiv(cx)-1), i1 = std::min(WW-1, fdiv(cx+W)+1), j0 = std::max(0, fdiv(cy)-1), j1 = std::min(WH-1, fdiv(cy+H)+1); const bool inGame = !titleOpen && !loginUi.open && !worldsOpen;
  auto look = [&](int i, int j) -> const R& { const int k = tiles[j*WW+i], v = (i*7+j*13+(i*j&3))%3; if (joins(k)) return edgeOf(k, sides(i, j, isFull), v); const R* mv = movingSpr(k, i, j, now); return mv ? *mv : itemSpr(k); };
  static std::vector<signed char> mist; if (mist.empty()) mist.assign(BLOCK+SEED+2, -1);
  auto foggy = [&](int k) { if (k < 0 || k >= int(mist.size())) return false; if (mist[k] < 0) mist[k] = G.misty.count("t_"+itemImg(k)) > 0; return mist[k] > 0; };
  // a wall ends with a thin dark line, too
  if (inGame) for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) if (walls[j*WW+i] && !isFull(i, j)) { const int x = i*T-cx, y = j*T-cy; auto open = [&](int a, int b) { return a >= 0 && b >= 0 && a < WW && b < WH && !isWall(a, b); }; const R& q = joins(walls[j*WW+i]) ? edgeOf(walls[j*WW+i], sides(i, j, isWall), (i*7+j*13+(i*j&3))%3) : itemSpr(walls[j*WW+i]); if (open(i, j-1)) G.ink(q, x, y-1, T, T); if (open(i, j+1)) G.ink(q, x, y+1, T, T); if (open(i-1, j)) G.ink(q, x-1, y, T, T); if (open(i+1, j)) G.ink(q, x+1, y, T, T); }
  for (int layer = 0; layer < 2 && inGame; layer++) { for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) {
    const int key = j*WW+i, k = tiles[key], x = i*T-cx, y = j*T-cy, v = k == LAVA ? int(now*5)%4 : (i*7+j*13+(i*j&3))%3, E = joins(k) ? sides(i, j, isFull) : -1; const bool clear = seeThrough(k); auto d = dmg.find(key); auto tr = trees.find(key);
    if (!layer && walls[key] && (!solid(k) || clear || E != 0)) { const R* wm = movingSpr(walls[key], i, j, now); const R& wr = wm ? *wm : edgeOf(walls[key], joins(walls[key]) ? sides(i, j, isWall) : 0, (i*7+j*13+(i*j&3))%3); G.draw(wr.w > 0 ? wr : itemSpr(walls[key]), x, y, T, T); if (!solid(k) || clear) for (int z : {2}) { if (solid(at(i, j-1))) G.fill(x, y, T, z, 0, 30); if (solid(at(i-1, j))) G.fill(x, y, z, T, 0, 30); if (solid(at(i+1, j))) G.fill(x+T-z, y, z, T, 0, 30); } }
    if (!layer) { if (k == WATER) G.draw(G.get("water_"+std::to_string(int(at(i, j-1) != WATER))+"_"+std::to_string(int(now*4)%4)), x, y, T, T); continue; }
    if (k && k != WATER) { auto wh = k == ROULETTE ? spins.find(key) : spins.end(); const R& s = E >= 0 ? edgeOf(k, E, v) : wh != spins.end() && wh->second.turning ? G.get("wheel_"+std::to_string(int(wh->second.t*22)%8)) : k == FURNACE && cooking.count(key) ? G.get("a_furnace_on_"+std::to_string(int(now*9)%8)) : [&]() -> const R& { const R* mv = movingSpr(k, i, j, now); return mv ? *mv : itemSpr(k); }(); auto q = pop.find(key); int z = q == pop.end() ? 0 : int(std::round(q->second/.14*5)), sh = d != dmg.end() && d->second.t > 3.94 ? (d->second.n%2 ? 1 : -1) : 0; if (s.w) G.draw(s, x-z+sh, y-z, T+2*z, T+2*z); else { G.fill(x-z+sh, y-z, T+2*z, T+2*z, itemCol(k, 1) ? itemCol(k, 1) : 0x203040); G.fill(x-z+sh+2, y-z+2, T+2*z-4, T+2*z-4, itemCol(k, 0) ? itemCol(k, 0) : 0x6090c0); } if (wh != spins.end() && !wh->second.turning && wh->second.n >= 0) { const int n = wh->second.n; G.fill(x+8, y+10, 16, 11, 0x10161c); G.fill(x+9, y+11, 14, 9, !n ? 0x1c9040 : redPocket(n) ? 0xc82034 : 0x343440); drawNum(n, x+16, y+12); }
      if (k == ENTRANCE) { auto g = gates.find(key); G.fill(x+14, y+1, 4, 3, 0x1c2848); G.fill(x+15, y+1, 2, 2, g == gates.end() || !g->second.on ? 0x8090a0 : g->second.open ? 0x60ff60 : 0xff4040); }
      if (itemGlow(k)) lamps.push_back({x+16, y+16}); if (k == ATM) { auto ai = atms.find(key); bool rdy = ai != atms.end() && ai->second <= now; if (rdy) { lamps.push_back({x+16, y+16}); if (int(now*3)%2) G.fill(x+22, y+11, 2, 2, 0xa8ff70); } else G.fill(x+22, y+11, 2, 2, 0xe04040); } }
    if (tr != trees.end()) { auto& t = tr->second; double q = 1-(t.end-now)/t.total; string a = t.k > BLOCK ? "f"+std::to_string((t.k-BLOCK-1)/5) : std::to_string(t.k); G.draw(G.get(q >= 1 ? "ripe_"+a+"_"+std::to_string(t.n) : "tree_"+a+"_"+std::to_string(std::clamp(int(q*4), 0, 3))), x+(d != dmg.end() && d->second.t > 3.85), y, T, T); }
    else if (d != dmg.end()) G.draw(G.get("t_crack"+std::to_string(std::clamp(int(std::ceil(3.*d->second.n/d->second.hp)), 1, 3))), x, y, T, T); }
    if (layer) {   // different blocks side by side: a thin seam
      for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) if (isFull(i, j)) { const int k = tiles[j*WW+i], x = i*T-cx, y = j*T-cy; if (isFull(i+1, j) && at(i+1, j) != k) G.fill(x+T-1, y, 1, T, 0x181226, 150); if (isFull(i, j+1) && at(i, j+1) != k) G.fill(x, y+T-1, T, 1, 0x181226, 150); }
      break; }
    auto free = [&](int i, int j) { return i >= 0 && j >= 0 && i < WW && j < WH && !isFull(i, j); }; auto tree = [&](const auto& t) -> const R& { const double q = 1-(t.end-now)/t.total; const string a = t.k > BLOCK ? "f"+std::to_string((t.k-BLOCK-1)/5) : std::to_string(t.k); return G.get(q >= 1 ? "ripe_"+a+"_"+std::to_string(t.n) : "tree_"+a+"_"+std::to_string(std::clamp(int(q*4), 0, 3))); };
    for (int pass = 0; pass < 2; pass++) for (int j = j0; j <= j1; j++) for (int i = i0; i <= i1; i++) { const int key = j*WW+i, k = tiles[key], x = i*T-cx, y = j*T-cy; if (auto t = trees.find(key); t != trees.end()) { if (!pass) G.ink(tree(t->second), x+3, y+2, T, T, 60); continue; }
      if (!k || k == WATER || k == LAVA) continue; const bool full = isFull(i, j), u = free(i, j-1), d = free(i, j+1), l = free(i-1, j), r = free(i+1, j); if (full && !u && !d && !l && !r && !free(i+1, j+1)) continue;
      if (foggy(k)) { if (!pass) G.fill(x+3, y+4, T, T, 0, 26); else { auto other = [&](int a, int b) { return free(a, b) && tiles[b*WW+a] != k; }; if (other(i, j-1)) G.fill(x, y-1, T, 1, 0x181226); if (other(i, j+1)) G.fill(x, y+T, T, 1, 0x181226); if (other(i-1, j)) G.fill(x-1, y, 1, T, 0x181226); if (other(i+1, j)) G.fill(x+T, y, 1, T, 0x181226); } continue; }
      const R& s = look(i, j); if (!pass) { G.ink(s, x+3, y+4, T, T, 82); continue; }
      if (!full || u) G.ink(s, x, y-1, T, T); if (!full || d) G.ink(s, x, y+1, T, T); if (!full || l) G.ink(s, x-1, y, T, T); if (!full || r) G.ink(s, x+1, y, T, T); }
    }
  for (auto& [x, y] : lamps) { R d{x-64, y-64, 128, 128}; SDL_RenderCopy(G.r, glow, nullptr, &d); }
  for (auto& [id, d] : drops) drawDrop(d, d.x-cx, d.cy-cy-1+(d.cy == d.y ? sin(d.t*4)*1.5 : 0));
  for (auto& q : tunes) for (int n = 0; n < 2; n++) { const double u = std::fmod(now*.7+n*.5, 1.); G.alpha(int(255*(1-u))); const R& r = G.get("ui_note"); G.draw(r, q.first%WW*T+16-cx+int(sin(u*6+n*3)*5)+(n ? 5 : -9), q.first/WW*T-cy-int(u*20)-2, r.w, r.h); } G.alpha(255);
  for (auto& [id, o] : mobs) { const bool moves = std::fabs(o.tx-o.x) > .6 || o.kind; const R& s = G.get("mob_"+std::to_string(o.kind)+"_"+std::to_string(moves ? int(o.t*(o.kind ? 9 : 6))%2 : 1)); const int x = int(std::round(o.x))-cx-s.w/2, y = int(std::round(o.y))-cy-s.h; if (o.hurt > 0) G.tint(130); if (o.face) G.flip(s, x, y); else G.draw(s, x, y, s.w, s.h); G.tint(255); const int full = o.kind ? 3 : 6; if (o.hp < full) { G.fill(x+s.w/2-9, y-6, 18, 4, 0x10161c); G.fill(x+s.w/2-8, y-5, 16*std::max(0, o.hp)/full, 2, 0xf83c54); } }
  for (auto& [id, o] : others) drawPet(o, cx, cy); if (ready) drawPet(pl, cx, cy);
  if (npcOn) drawPerson(npc, cx, cy);
  // rings: a twin beside whoever wears the Gemini Ring, a cloud under the Cloud Ring
  auto ringFx = [&](const Entity& e) { if (e.worn("ring") == GEMINI_RING) { Entity twin = e; twin.x += e.face ? -26 : 26; twin.t += .13; drawPerson(twin, cx, cy); } if (afloat(e)) { const R& c = G.get("fx_cloud"); const bool ending = &e == &pl && puffy.t < 1.2 && int(now*10)%2; if (e.hidden || ending) G.alpha(120); G.draw(c, int(std::round(e.x))-cx-c.w/2, int(std::round(e.y))-cy-4+int(std::round(sin(now*4))), c.w, c.h); G.alpha(255); } };
  for (auto& [id, o] : others) { ringFx(o); drawPerson(o, cx, cy); } if (ready) ringFx(pl); std::vector<rig::M> M; if (ready) M = drawPerson(pl, cx, cy);
  for (auto& [id, l] : lines) if (const Entity* e = who(id)) { const int ax = int(std::round(e->x))-cx+(e->face ? 32 : -32), ay = int(std::round(e->y))-cy-30, bx = l.key%WW*T+16-cx, by = l.key/WW*T-cy+int(l.s == 2 ? 6+sin(l.t*30)*2 : 3+sin(now*3)*1.4), n = std::max(1, std::max(std::abs(bx-ax), std::abs(by-ay))); for (int k = 0; k <= n; k++) { const double u = double(k)/n; G.fill(int(std::round(ax+(bx-ax)*u)), int(std::round(ay+(by-ay)*u+(l.s == 2 ? 0 : 14)*4*u*(1-u)*.5)), 1, 1, 0xf0f8ff, 220); } const R& r = G.get("bobber"); G.draw(r, bx-2, by-3, r.w, r.h); }
  // a second, thinner layer of water covers whoever swims
  if (!titleOpen && !loginUi.open && !worldsOpen) for (int j = std::max(0, fdiv(cy)); j <= std::min(WH-1, fdiv(cy+H)); j++) for (int i = std::max(0, fdiv(cx)); i <= std::min(WW-1, fdiv(cx+W)); i++) if (tiles[j*WW+i] == WATER) { G.alpha(95); G.draw(G.get("water_"+std::to_string(int(at(i, j-1) != WATER))+"_"+std::to_string(int(now*4)%4)), i*T-cx, j*T-cy, T, T); G.alpha(255); }
  for (auto& f : fly) if (Entity* o = who(f.who)) { double q = f.t*f.t; drawDrop(f.d, f.d.x+(o->x-f.d.x)*q-cx, f.d.y+(o->y-16-f.d.y)*q-cy); }
  for (auto& b : bits) G.fill(int(std::round(b.x))-cx, int(std::round(b.y))-cy, b.s, b.s, b.c);
  for (auto& b : booms) { const R& s = G.get("boom"); const double q = b.t/.34; const int w = int((.5+q)*T*(b.r*2+.4)); G.alpha(int(255*std::min(1., 2.2*(1-q)))); G.draw(s, int(b.x)-cx-w/2, int(b.y)-cy-w/2, w, w); } G.alpha(255);
  for (auto& s : sparks) { double q = s.t/s.l; if (q < .88 || int(s.t*30)%2) { if (s.z == 3) { G.col(0xd8f4ff, 200); R d{int(s.x+sin(s.t*9)*2)-cx, int(s.y)-cy, 3, 3}; SDL_RenderDrawRect(G.r, &d); continue; } const R& r = G.get("star_"+std::to_string(std::min(2, s.z+(q > .45)+(q > .75)))); G.draw(r, int(std::round(s.x-r.w/2.))-cx, int(std::round(s.y-r.h/2.))-cy, r.w, r.h); } }
  if (ready && tool != WRENCH && mouse.inside) { auto [x, y] = toWorld(mouse.x, mouse.y); int i = fdiv(x), j = fdiv(y); if (reach(i, j)) { G.col(0xffffff, mouse.world ? 190 : 76); R d{i*T-cx, j*T-cy, T, T}; SDL_RenderDrawRect(G.r, &d); } }
  if (bones && ready) { auto to = [&](int n) { double u = M[n].e-10.5+40.5; if (pl.face) u = BW-u; return SDL_Point{int(std::round(pl.x))-cx-40+int(u), int(std::round(pl.y))-cy-60+int(M[n].f-34+60)}; }; for (int i = 0; i < rig::NB; i++) { auto a = to(i); G.col(0x5fe0ff); if (rig::BONES[i].parent >= 0) { auto b = to(rig::BONES[i].parent); SDL_RenderDrawLine(G.r, a.x, a.y, b.x, b.y); } } for (int i = 0; i < rig::NB; i++) { auto a = to(i); G.fill(a.x, a.y, 1, 1, 0xffffff); } }
  SDL_SetRenderTarget(G.r, nullptr); R d{0, 0, int(W*S), int(H*S)}; SDL_RenderCopy(G.r, low, nullptr, &d);
}
static void bubble(R b, int p, int ax, int a) { auto rr = [&](unsigned c, int x, int y, int w, int h) { G.fill(x, y, w, h, c, a); }; rr(0x10161c, b.x+p, b.y, b.w-2*p, b.h); rr(0x10161c, b.x, b.y+p, b.w, b.h-2*p); rr(0xffffff, b.x+p, b.y+p, b.w-2*p, b.h-2*p); rr(0xc4d8e8, b.x+p, b.y+b.h-2*p, b.w-2*p, p); if (ax >= 0) for (int i = 0; i < 4; i++) { int u = (4-i)*p; rr(0x10161c, ax-u-p, b.y+b.h-p+i*p, 2*u+2*p, p); rr(i ? 0xffffff : 0xc4d8e8, ax-u, b.y+b.h-p+i*p, 2*u, p); } }
static void drawTalk() {
  for (auto& [id, o] : others) drawTag(o); drawTag(pl);
  if (npcOn) { const int f = tagScale(), x = int((npc.x-camX)*S), y = int((npc.y-camY-58)*S); G.center("Ringmaster", x, y-8*f, f, 0xffd23c, 0x181226); if (!quest.stage || quest.have >= quest.need) G.center(quest.stage ? "?" : "!", x, y-26*f+int(sin(secs()*5)*2*f), 2*f, quest.stage ? 0x7cff5c : 0xffe45c, 0x181226); }
  // hearts and air, only while something is missing
  { const int k = G.small(); int y = tagBounds(pl).y-3*k; auto row = [&](const char* n, int on, int all) { const R& s = G.get(n); y -= (s.h+1)*k; int x = int((pl.x-camX)*S)-all*(s.w+1)*k/2; for (int i = 0; i < all; i++, x += (s.w+1)*k) { G.alpha(i < on ? 255 : 70); G.draw(s, x, y, s.w*k, s.h*k); } G.alpha(255); }; if (pl.hp < 4 && !pl.dying) row("ui_heart", pl.hp, 4); if (pl.breath < .995 && !pl.dying) row("ui_air", int(std::ceil(pl.breath*8)), 8); }
  const int P = G.P, f = G.small(); for (auto& q : floats) G.center(q.s, int((q.x-camX)*S), int((q.y-camY)*S), f, 0xffffff, 0x181226, int(255*std::min(1., q.t*2)));
  for (auto& [key, g] : gates) if (!g.label.empty() && std::hypot(key%WW*T+16-pl.x, key/WW*T+16-pl.y) < 7*T) G.center(g.label, int((key%WW*T+16-camX)*S), int((key/WW*T-camY)*S)-10*f, f, 0xfff4c8);
  std::vector<R> boxes; auto one = [&](const Entity& e) { if (e.say.t <= 0 || deal.s) return; auto L = Gfx::wrap(e.say.s, 95*P, f); int w = 0; for (auto& l : L) w = std::max(w, Gfx::width(l, f)); R b{0, 0, w+10*P, int(L.size())*12*f+6*P}; int ax = int((e.x-camX)*S); b.x = std::clamp(ax-b.w/2, 3*P, std::max(3*P, VW-b.w-3*P)); int y0 = b.y = std::min(int((e.y-camY-headTop(e)+2)*S), tagBounds(e).y)-b.h-4*P; for (int n = 0; n < 8; n++) { auto o = std::find_if(boxes.begin(), boxes.end(), [&](const R& q) { return SDL_HasIntersection(&q, &b); }); if (o == boxes.end()) break; b.y = o->y-b.h-3*P; } b.y = std::max(3*P, b.y); boxes.push_back(b);
    int a = int(255*std::min(1., e.say.t*3)); bubble(b, P, b.y == y0 ? ax : -1, a); for (size_t i = 0; i < L.size(); i++) G.center(L[i], b.x+b.w/2, b.y+4*P+int(i)*12*f+f, f, 0x10161c, -1, a); }; one(pl); for (auto& o : others) one(o.second); }

// ---------- interface ----------
// Buttons are drawn and tested in one go. A press belongs to the topmost thing drawn under it last frame.
static std::vector<R> hot, hotPrev; static bool chatOpen = false, drawer = false, store = false; static string typed; static int storeY = 0, bagY = 0, logY = 0; static string shelf, picked;   // open shelf of the store ("" is the front page) and the chosen offer
struct Button { string s; std::function<void()> f; bool buy = false; }; static struct { bool open = false, mixes = false, main = false, lock = false, me = false; string title, text; int icon = 0; std::vector<Button> b; int y = 0; } dlg;
static bool same(const R& a, const R& b) { return a.x == b.x && a.y == b.y && a.w == b.w && a.h == b.h; }
static bool over(const R& r) { return mouse.inside && in(r, mouse.x, mouse.y); }
static bool pressing(const R& r) { hot.push_back(r); return mouse.down && !mouse.world && same(mouse.owner, r); }
static std::map<string, R> spots;   // where named buttons were drawn, for the self check
static bool click(const R& r) { hot.push_back(r); return mouse.up && same(mouse.owner, r) && in(r, mouse.x, mouse.y); }
static bool kbdOpen() {
#if defined(__APPLE__) && TARGET_OS_IPHONE
  return underlands_ios_kbd_visible() != 0;
#else
  return SDL_IsTextInputActive() == SDL_TRUE;
#endif
}
static void setKbd(bool on) {
#if defined(__APPLE__) && TARGET_OS_IPHONE
  underlands_ios_set_kbd(win, on ? 1 : 0);
#else
  if (on && !SDL_IsTextInputActive()) SDL_StartTextInput();
  if (!on && SDL_IsTextInputActive()) SDL_StopTextInput();
#endif
}
static void typing() {
#if defined(__APPLE__) && TARGET_OS_IPHONE
  const bool any = chatOpen || worldsOpen || form.open || acnt.open || loginUi.open;
  if (!any) setKbd(false);
#else
  bool on = chatOpen || worldsOpen || form.open || acnt.open || loginUi.open;
  setKbd(on);
#endif
}
static void openChat(bool v) { chatOpen = v; typed.clear(); logY = 0; keys.clear();
#if defined(__APPLE__) && TARGET_OS_IPHONE
  setKbd(v);
#else
  typing();
#endif
}
static void showLobby() { titleOpen = loginUi.open = false; if (worldsOpen) return; { worldsOpen = true; typed = conf["lastw"].s.empty() ? "START" : conf["lastw"].s; } chatOpen = store = dlg.open = form.open = drawer = false; amt.item = 0; snd.music(0, 0, 0); keys.clear(); fingers.clear(); fingerWorld = false;
#if defined(__APPLE__) && TARGET_OS_IPHONE
  setKbd(false);
#else
  typing();
#endif
}
static void bought() { dlg.open = false; }
static void enter(string n) { static const std::pair<const char*, const char*> TR[] = {{"İ","I"},{"ı","I"},{"Ş","S"},{"ş","S"},{"Ğ","G"},{"ğ","G"},{"Ü","U"},{"ü","U"},{"Ö","O"},{"ö","O"},{"Ç","C"},{"ç","C"}}; for (auto& [a, b] : TR) for (size_t p; (p = n.find(a)) != string::npos;) n.replace(p, strlen(a), b);
  string o; for (char c : n) if (c != ' ') o += char(toupper((unsigned char)c)); if (o.empty() || o.size() > 16 || !std::all_of(o.begin(), o.end(), [](unsigned char c) { return isalnum(c) && c < 128; })) return toast("Use only letters and numbers"); goWorld = o; worldsOpen = false; setKbd(false); send(J::obj({{"t","enter"}, {"w",o}})); }
static double lobbyT = 0;
static void leaveWorld() { cameFrom = worldName; goWorld.clear(); worldName.clear(); ready = false; send(J::obj({{"t","exit"}})); }
static void dialog(string title, string text, std::vector<Button> b, int icon = 0) {
#if defined(__APPLE__) && TARGET_OS_IPHONE
  setKbd(false);
#endif
  dlg.open = true; dlg.mixes = dlg.main = dlg.lock = dlg.me = false; dlg.y = 0; dlg.title = std::move(title); dlg.text = std::move(text); dlg.b = std::move(b); dlg.icon = icon; }
static void shut() { dlg.open = false; }
static void openWorldClearDialog() {
  if (dlg.open) return;
  mouse.down = mouse.world = false; fingerWorld = false;
  dialog("World Clearer", "Clear every block, wall, water, lava and tree in "+worldName+"? Bedrock, Locks and your Main Door will stay.", {{"Clear World!", [] { shut(); send(J::obj({{"t","clearworld"}})); }, true}, {"Cancel", shut}}, WORLD_CLEARER);
}
static void named(const string& s) { namedS = s; namedT = 1.5; }
static bool serverKnows();
static void itemMenu(int n) { int b_id = isSeed(n) ? n-SEED : n; string info = itemInfo(b_id), wear = itemWear(b_id); string s = isGear(n) || isFish(n) ? isFish(n) ? info+" Sells for "+std::to_string(itemGem(n))+" gems." : info+" Rarity: "+std::to_string(itemRare(b_id))+"." : isSeed(n) ? "Plant it on top of a block. Grows in "+clockS(itemGrow(b_id))+". Plant a different seed on the growing tree to splice them." : isSpecialTool(b_id) ? info+" Rarity: "+std::to_string(itemRare(b_id))+"." : std::to_string(itemHp(b_id))+" hits to break"+(itemLock(b_id) || n == ATM || itemDecor(b_id) ? ". "+info : ", drops up to "+std::to_string(itemGem(b_id))+" gems."+(n == LAVA ? " Burns on touch." : itemBg(b_id) ? " Goes in the background." : ""));
  std::vector<Button> b; if (n == WORLD_CLEARER) b.push_back({"Use Now", [] { shut(); openWorldClearDialog(); }, true}); if (isFish(n)) { const int c = inv.count(n) ? inv[n] : 0; auto sell = [n](int k) { shut(); if (serverKnows()) send(J::obj({{"t","sell"}, {"item",n}, {"n",k}})); }; b.push_back({"Sell One", [sell] { sell(1); }}); if (c > 1) b.push_back({"Sell All ("+money(c*itemGem(n))+" gems)", [sell, c] { sell(c); }, true}); } if (isGear(n)) b.push_back({pl.worn(wear.c_str()) == n ? "Take Off" : "Wear", [n] { shut(); send(J::obj({{"t","wear"}, {"item",n}})); }}); b.push_back({"OK", shut}); dialog(itemName(n), s, b, n); }
static void peopleMenu() { string s = owner.empty() ? "" : "Owner: "+owner+". "; s += "Here now: "+pl.name+" (you)"; for (auto& o : others) s += ", "+o.second.name; dialog(worldName, s, {{"Close", shut}}); }
static void openStore() { store = true; storeY = 0; shelf.clear(); picked.clear(); shut(); keys.clear(); }
static string money(int n) { string s = std::to_string(n); for (int i = int(s.size())-3; i > 0; i -= 3) s.insert(i, ","); return s; }
static void serverOld() { toast("The server does not support this yet, it needs an update"); }
static bool serverKnows() { if (!newRules) toast("The server does not support this yet, it needs an update"); return newRules; }
static void askTrade(int id) { shut(); if (serverKnows()) send(J::obj({{"t","trade"}, {"a","ask"}, {"id",id}})); }
static void lockMenu(int k) { if (owner.empty()) return; string s = mine ? "You own this world. People you add to the lock can build and break here, but cannot remove the lock." : "Owner: "+owner+". "+(can ? "You are on the lock, so you can build and break here." : "Only the owner and people on the lock can build and break here."); dialog(itemName(k), s, {{"Close", shut}}, k); dlg.lock = mine; }
static void invis() { send(J::obj({{"t","mod"}, {"a","invis"}, {"on",!pl.hidden}})); }
static void profile() { meInfo.played = -1; dialog(pl.name, "", {}); dlg.me = true; dlg.y = 0; send(J::obj({{"t","me"}})); }
static string questLine() { const string n = std::to_string(quest.need); return quest.stage == 1 ? "Break "+n+" blocks" : quest.stage == 2 ? "Harvest "+n+" trees" : quest.stage == 3 ? "Catch "+n+" fish" : quest.stage == 4 ? "Defeat "+n+" cave creatures" : "Bring "+n+" "+itemName(quest.item); }
static void questTalk(int won, bool paid) {
  static const char* ACT[] = {"", "Act 1 of 5: The Strongman", "Act 2 of 5: The Gardener", "Act 3 of 5: The Angler", "Act 4 of 5: The Beast Tamer", "Act 5 of 5: The Grand Finale"};
  static const char* WHY[] = {"", "Show the crowd some muscle! Any block in any world counts, but not in the fairground itself.", "Plant seeds and punch the trees when they are ripe.", "Equip a Fishing Rod and cast it into any water. There is a pond right by the big wheel.", "Zombies and bats hide in the caves deep below every world.", "I need these for the last show. I will take them when you hand them in."};
  auto ask = [](const char* a) { return [a] { shut(); report(true); send(J::obj({{"t","ring"}, {"a",a}})); }; };
  if (won || (paid && !quest.stage)) return dialog("Bravo!", won ? "What a show! The crowd goes wild, and the "+itemName(won)+" is yours. "+string(item(won)->info)+" Tap it in your inventory to put it on." : "You already own every ring, so here are 5,000 gems instead!", {{"Take a Bow", shut, true}, {"Play Again", ask("start")}}, won ? won : GEM);
  if (!quest.stage) return dialog("The Ringmaster", "Welcome to the CARNIVAL! Finish my five acts and one of five magic rings is yours: clouds, twins, winds, fortune or force. Each act pays gems, too."+string(quest.done ? " You have done this "+std::to_string(quest.done)+(quest.done == 1 ? " time." : " times.") : ""), {{"Start the Show!", ask("start"), true}, {"Maybe Later", shut}}, CLOUD_RING);
  const bool full = quest.have >= quest.need; std::vector<Button> b; if (full) b.push_back({quest.stage == 5 ? "Hand Over & Win a Ring" : "Next Act (+"+std::to_string(quest.stage*100)+" gems)", ask("turn"), true}); b.push_back({full ? "Not Yet" : "On My Way!", shut}); if (!full) b.push_back({"Give Up", [ask] { shut(); dialog("Give Up?", "All five acts start over.", {{"Keep Going", shut, true}, {"Give Up", ask("quit")}}, CLOUD_RING); }});
  dialog(ACT[quest.stage], string(paid ? "Marvellous! On to the next one. " : "")+questLine()+". ("+std::to_string(std::min(quest.have, quest.need))+"/"+std::to_string(quest.need)+") "+(full ? "You did it!" : WHY[quest.stage]), b, quest.stage == 5 ? quest.item : CLOUD_RING);
}
static void personMenu(int id, const string& name) { std::vector<Button> b{{"Trade", [id] { askTrade(id); }, true}}; string s = "Playing in this world."; if (auto o = others.find(id); o != others.end() && o->second.lv) s = "Level "+std::to_string(o->second.lv)+". "+s; if (mine) { int n = 0; for (auto& f : friendsL) if (f["id"].i() == id) n = f["n"].i(); if (n) s += " On the lock."; b.push_back({n ? "Remove Access" : "Add to Lock", [id, n] { shut(); if (serverKnows()) send(n ? J::obj({{"t","access"}, {"n",n}}) : J::obj({{"t","access"}, {"id",id}})); }}); } if (pl.mod) for (const char* a : {"kick", "mute"}) b.push_back({string(a) == "kick" ? "Kick" : "Mute 10 min", [a, name] { shut(); send(J::obj({{"t","mod"}, {"a",a}, {"name",name}, {"min",10}})); }}); b.push_back({"Close", shut}); dialog(name, s, b); if (auto o = others.find(id); o != others.end() && o->second.mod) dlg.text = "Moderator. "+dlg.text; }
static void deals(const char* a, J m = J::obj()) { m.set("t", "trade"); m.set("a", a); send(m); }
static void tradeMsg(const J& m) {
  if (m["s"].t == J::Str) { const int id = m["id"].i(); sfx("chat"); return dialog("Trade Request", m["name"].s+" wants to trade with you.", {{"Accept", [id] { shut(); deals("ask", J::obj({{"id",id}})); }, true}, {"Decline", [id] { shut(); deals("no", J::obj({{"id",id}})); }}}); }
  const int was = deal.s, v = m["v"].i(); deal.s = m["s"].i(); if (!deal.s) { amt.item = 0; drawer = false; return; } if (!was) { store = chatOpen = form.open = false; drawer = true; amt.item = 0; keys.clear(); shut(); typing(); sfx("pick"); } if (v != deal.v || !was) deal.wait = .8; if (deal.s == 2) amt.item = 0;
  deal.v = v; deal.id = m["id"].i(); deal.name = m["name"].s; for (int k : {0, 1}) { const J& q = m[k ? "you" : "me"]; deal.items[k].clear(); for (auto& [i, n] : q["items"].o) if (clientIsItem(atoi(i.c_str()))) deal.items[k][atoi(i.c_str())] = n.i(); deal.ok[k] = q["ok"].yes(); } }
static void mainMenu() {
  std::vector<Button> b = {{"Exit World", [] { shut(); leaveWorld(); }}, {"Shop", openStore}, {"Respawn", [] { shut(); die(); }}};
  if (!local && hasAccounts && !steam.on && account.empty()) b.push_back({"Register", [] { shut(); openAcct(true); }, true});
  b.push_back({"Back", shut});
  dialog(worldName, "", std::move(b)); dlg.main = true;
}
static void mixMenu() { dialog("Splicing", "", {{"Close", shut}}); dlg.mixes = true; }
static J spotJ(const char* t, int key) { return J::obj({{"t",t}, {"i",key%WW}, {"j",key/WW}}); }
static void fitMsg(const J& m) {
  const int key = m["key"].i(); if (m["k"].i() == ENTRANCE) { shut(); form.open = true; form.key = key; form.cur = 0; form.f[0] = m["label"].s; form.f[1] = m["id"].s; form.f[2] = m["to"].s; form.pub = m["open"].yes(); keys.clear(); return typing(); }
  if (m["k"].i() == FURNACE) { const auto& h = m["have"].a; if (h.size() != 3) return; const int c = h[0].i(), w = h[1].i(), l = h[2].i(); const bool full = c > 0 && w > 0 && l >= FURNACE_LOVE; auto line = [](int n, int want, const char* s) { return std::to_string(n)+"/"+std::to_string(want)+" "+s; };
    std::vector<Button> b; b.push_back({"Close the Furnace", [key] { shut(); send(spotJ("cook", key)); }, full}); b.push_back({"Take Everything Out", [key] { shut(); send(spotJ("empty", key)); }}); b.push_back({"Leave Open", shut}); return dialog("Furnace", "Inside: "+line(l, FURNACE_LOVE, "Golden Love Blocks, ")+line(c, 1, "Golden Love Crystal, ")+line(w, 1, "Angel Wings. ")+(full ? "Everything is in. Close it!" : "Stand next to it, face it and drop the items in."), b, FURNACE); }
  const int on = m["n"].i(); std::vector<Button> b; for (int n = 1; n <= NTUNES; n++) b.push_back({TUNES[n-1], [key, n] { shut(); J q = spotJ("tune", key); q.set("n", n); send(q); }, n == on}); b.push_back({"Mute", [key] { shut(); J q = spotJ("tune", key); q.set("n", 0); send(q); }}); b.push_back({"Close", shut}); dialog("Music Box", on ? string("Now playing: ")+TUNES[on-1]+"." : "Pick a song. Everyone nearby will hear it.", b, MUSICBOX); }
// Growtopia-style quick slots: the fist stays first, the last things you picked follow
constexpr int QFIST = -2, QWRENCH = -3, NQUICK = 6; static int quick[NQUICK] = {QFIST, QWRENCH, 0, 0, 0, 0};
static int holding() { return tool == FIST ? QFIST : tool == WRENCH ? QWRENCH : held; }
static void choose(int q) { if (!q) return; if (q == holding() && isGear(q) && !deal.s) return send(J::obj({{"t","wear"}, {"item",q}})); if (q == QFIST) tool = FIST; else if (q == QWRENCH) tool = WRENCH; else { held = q; tool = ITEM; } named(q == QFIST ? "Fist" : q == QWRENCH ? "Wrench" : itemName(q)); if (std::find(quick, quick+NQUICK, q) == quick+NQUICK) { for (int k = NQUICK-1; k > 1; k--) quick[k] = quick[k-1]; quick[1] = q; } }
// a double tap turns 100 World Locks into a Platinum Lock and back; the first tap just picks
static void tapItem(int n) { static int last = 0; static double when = -9; const bool twice = n == last && secs()-when < .45; last = n; when = twice ? -9 : secs(); if (!twice || (n != LOCK && n != PLATINUM) || deal.s) return choose(n); if (n == LOCK && inv[LOCK] < PLATINUM_WORTH) return toast("Collect "+std::to_string(PLATINUM_WORTH)+" World Locks to make a Platinum Lock"); if (serverKnows()) send(J::obj({{"t","fuse"}, {"item",n}})); }
static void pickSlot(int i) { if (i >= 0 && i < NQUICK) choose(quick[i]); }
static void howMany(int item, decltype(amt.what) what) { amt.item = item; amt.what = what; amt.typed = false; amt.n = what == amt.TRASH ? 1 : inv[item]; }
static void sendAmt() { const int k = amt.item, n = std::clamp(amt.n, 0, inv.count(k) ? inv[k] : 0); amt.item = 0; if (amt.what == amt.OFFER) deals("offer", J::obj({{"item",k}, {"n",n}})); else if (n) send(J::obj({{"t",amt.what == amt.DROP ? "toss" : "trash"}, {"item",k}, {"n",n}})); }
static void icon(int n, int x, int y, int box) { const R& s = n == GEM ? G.get("ui_gem") : itemSpr(n); if (!s.w) { int b = isSeed(n) ? n-SEED : n; G.fill(x+box/8, y+box/8, box*3/4, box*3/4, itemCol(b, 1) ? itemCol(b, 1) : 0x203040); G.fill(x+box/6, y+box/6, box*2/3, box*2/3, itemCol(b, 0) ? itemCol(b, 0) : 0x6090c0); return; } int m = std::max(s.w, s.h); double k = m <= 16 ? box/16. : double(box)/m; int w = int(s.w*k), h = int(s.h*k); G.draw(s, x+(box-w)/2, y+(box-h)/2, w, h); }
static bool textButton(const R& r, const string& s, const char* skin, int line, int f) { spots[s] = r; bool c = click(r), p = mouse.down && same(mouse.owner, r) && over(r); G.tint(p ? 210 : 255); G.panel(skin, r); G.tint(255); G.center(s, r.x+r.w/2, r.y+(r.h-7*f)/2+(p ? G.P : 0), f, 0xffffff, line); return c; }
static bool hudButton(const string& spot, const string& n, const R& r, const char* frameSkin = nullptr) {
  spots[spot] = r; const bool c = click(r), p = mouse.down && same(mouse.owner, r) && over(r);
  const int d = p ? std::max(1, G.P/2) : 0;
  if (frameSkin) { G.tint(p ? 215 : 255); G.panel(frameSkin, r); G.tint(255); const R& s = G.get(n); const int k = s.w*G.P <= r.w-4*G.P && s.h*G.P <= r.h-4*G.P ? G.P : std::max(1, std::min((r.w-4*G.P)/std::max(1, s.w), (r.h-4*G.P)/std::max(1, s.h))); G.draw(s, r.x+(r.w-s.w*k)/2, r.y+(r.h-s.h*k)/2+d, s.w*k, s.h*k); }
  else { G.tint(p ? 225 : 255); G.draw(G.get(n), r.x, r.y+d, r.w, r.h); G.tint(255); }
  return c;
}
static void drawCell(int n, int x, int y, int cnt, bool on, bool check, bool dim = false) {
  const int P = G.P, f = G.small(), b = isSeed(n) ? n-SEED : n; G.draw(!n ? "cell_grey" : check ? "cell_orange" : n < 0 ? "cell_blue" : isGear(n) ? "cell_purple" : isSeed(n) ? "cell_green" : itemLock(b) || n == ATM || itemDecor(b) || isFish(b) ? "cell_tan" : "cell_blue", x, y, P); if (dim) G.alpha(90);
  if (n < 0) G.draw(n == QFIST ? "ui_iFist" : "ui_iWrench", x+2*P, y+2*P, P); else if (n) icon(n, x+2*P, y+2*P, 16*P); G.alpha(255); if (check) { const R& r = G.get("ui_check"); G.draw(r, x+8*P, y+9*P, r.w*P, r.h*P); } if (cnt > 0 && (cnt > 1 || !isGear(n))) { string s = std::to_string(cnt); G.text(s, x+19*P-Gfx::width(s, f), y+18*P-7*f, f); } if (on) G.draw("ui_sel", x-2*P, y-2*P, P); }
static R bagArea{}; static int hudChatBottom = 0;
// quick bar, and the scrollable inventory drawer below it with its four buttons
static void drawBag() {
  const int P = G.P, f = G.small(), c = 21*P, m = 4*P, bottomM = std::max(m, safeB), now = holding(); for (int& q : quick) if (q > 0 && !inv.count(q)) q = 0;
  for (int k = 1; k < 4; k++) if (!quick[k]) for (int n : order) if (n && std::find(quick, quick+NQUICK, n) == quick+NQUICK) { quick[k] = n; break; }
  const int qSlots = (VW-safeL-safeR) >= NQUICK*c+14*P ? NQUICK : 4;
  int hy = VH-c-5*P-bottomM; const bool tight = (VW-safeL-safeR) < qSlots*c+4*36*P+30*P;
  if (drawer) { std::vector<int> I{QFIST, QWRENCH}; for (int n : order) if (n) I.push_back(n);
    const int side = 56*P, cols = std::clamp((VW-safeL-safeR-2*m-side-19*P)/c, 4, 10), maxRows = (VH-bottomM) < 250*P ? 2 : 3, rows = std::clamp(((VH-bottomM)*34/100-9*P)/c, 2, maxRows);
    const int w = cols*c+18*P, h = rows*c+9*P, x = safeL+(VW-safeL-safeR-w-side-2*P)/2, y = VH-h-bottomM, total = std::max(rows, (int(I.size())+cols-1)/cols)*c, far = std::max(0, total-rows*c);
    R box{x, y, w, h}, area{x+5*P, y+5*P, cols*c, rows*c}, bar{x+w-11*P, area.y, 7*P, area.h}, barHit{bar.x-3*P, bar.y, bar.w+6*P, bar.h};
    R sb{x+w+2*P, y, side, std::min(h, 110*P)};
    hy = y-c-10*P; hot.push_back(box); G.panel("panel", box); bagArea = area;
    static bool bagDragActive = false, bagDragging = false; static int bagDragStartY = 0;
    if ((over(box) || over(sb)) && (mouse.wheel || std::fabs(mouse.wheelF) > 1e-4)) {
      const double step = std::fabs(mouse.wheelF) > 1e-4 ? mouse.wheelF : double(mouse.wheel);
      if (far > 0) bagY -= int(std::lround(step*c*.65));
      mouse.wheel = 0; mouse.wheelF = 0;
    }
    const int kh = far > 0 ? std::max(14*P, bar.h*rows*c/std::max(1, total)) : bar.h;
    if (pressing(barHit) && far > 0) bagY = (mouse.y-bar.y-kh/2)*far/std::max(1, bar.h-kh);
    if (mouse.down && !mouse.world && in(area, mouse.px, mouse.py) && !same(mouse.owner, barHit)) {
      if (!bagDragActive) { bagDragActive = true; bagDragStartY = bagY; }
      if (far > 0 && std::abs(mouse.y-mouse.py) >= 3*P) { bagDragging = true; bagY = bagDragStartY-(mouse.y-mouse.py); }
    }
    bagY = std::clamp(bagY, 0, far);
    G.fill(bar.x, bar.y, bar.w, bar.h, 0x181226, 235);
    const int ky = bar.y+(far > 0 ? bagY*(bar.h-kh)/far : 0);
    G.fill(bar.x, ky, bar.w, kh, far > 0 ? 0x9cdcf4 : 0x4a7e96);
    G.fill(bar.x+P, ky+P, bar.w-2*P, std::max(1, kh-2*P), far > 0 ? 0x4a98c0 : 0x2c566c);
    R clip{area.x-2*P, area.y-2*P, area.w+4*P, area.h+3*P}; SDL_RenderSetClipRect(G.r, &clip); int pick = 0;
    for (int i = 0; i < total/c*cols; i++) {
      R q{area.x+i%cols*c, area.y+i/cols*c-bagY, c, c}, seen; if (!SDL_IntersectRect(&q, &area, &seen)) continue;
      const int n = i < int(I.size()) ? I[i] : 0; int cnt = n > 0 ? inv[n] : 0; if (deal.s && n > 0 && deal.items[0].count(n)) cnt -= deal.items[0][n];
      const bool worn = isGear(n) && pl.worn(itemWear(n).c_str()) == n; drawCell(n, q.x, q.y, cnt, false, worn, deal.s && n > 0 && !cnt);
      if (n) { spots["#"+std::to_string(n)] = seen; if (click(seen) && !bagDragging) pick = n; }
    }
    for (size_t i = 0; i < I.size(); i++) if (I[i] == now) G.draw("ui_sel", area.x+int(i)%cols*c-2*P, area.y+int(i)/cols*c-bagY-2*P, P);
    SDL_RenderSetClipRect(G.r, nullptr);
    if (!mouse.down) { bagDragActive = false; bagDragging = false; }
    if (pick) tapItem(pick);
    hot.push_back(sb); G.panel("panel", sb); const char* L[] = {"RECYCLE","STORE","DROP","INFO"}; const int bh = (sb.h-10*P-3*P)/4;
    for (int i = 0; i < 4; i++) if (textButton({sb.x+5*P, sb.y+5*P+i*(bh+P), side-10*P, bh}, L[i], "blue", 0x143848, f)) { if (i == 1) { if (!deal.s) openStore(); } else if (tool != ITEM) toast("Pick an item from your inventory first"); else if (i == 3) itemMenu(held); else if (!deal.s) howMany(held, i ? amt.DROP : amt.TRASH); }
  }
  else {
    bagY = 0;
    if (tight) hy -= 36*P+4*P;
  }
  const int qbW = qSlots*c+9*P; R box{(VW-qbW)/2, hy, qbW, c+9*P}; hot.push_back(box);
  { const R& s = G.get("ui_handle"); const int hw = std::max(s.w*P, 38*P), hh = std::max(s.h*P, 9*P); R r{(VW-hw)/2, hy-hh+2*P, hw, hh}; spots["handle"] = r; if (click(r) && !deal.s) drawer = !drawer; G.draw(s, (VW-s.w*P)/2, hy-s.h*P+2*P, s.w*P, s.h*P); if (namedT > 0) G.center(namedS, VW/2, r.y-12*f, f, 0xffffff, 0x181226, int(255*std::min(1., namedT*3))); }
  G.panel("panel", box); for (int i = 0; i < qSlots; i++) { const int n = quick[i]; R q{box.x+5*P+i*c, hy+5*P, c, c}; drawCell(n, q.x, q.y, n > 0 ? inv[n] : 0, n == now, isGear(n) && pl.worn(itemWear(n).c_str()) == n); if (click(q)) tapItem(n); }
}
static int gemCount(int right, int y, double dt, bool pill = true) {
  const int P = G.P; gemPop = std::max(0., gemPop-dt); const int z = gemPop > 0 ? P : 0; const R& g = G.get("ui_gem"); string s = money(gems);
  const int f = Gfx::width(s, P) > 52*P ? G.small() : P, tw = Gfx::width(s, f), w = std::max(66*P, tw+30*P), h = 20*P;
  if (pill) { R box{right-w, y, w, h}; G.tint(over(box) ? 240 : 255); G.panel("panel", box); G.tint(255); G.draw(g, box.x+5*P-z, box.y+(h-13*P)/2-z, 16*P+2*z, 13*P+2*z); G.text(s, right-6*P-tw, box.y+(h-7*f)/2, f, 0xffe45c); return w; }
  G.draw(g, right-17*P-z, y-z, 17*P+2*z, 15*P+2*z); G.text(s, right-20*P-tw, y+8*P-7*f/2, f); return w;
}
static void drawHud(double dt) {
  const int P = G.P, f = G.small(), m = 6*P, padL = std::max(m, safeL+P), padR = std::max(m, safeR+P), padB = std::max(m, safeB), btn = 22*P, zm = 19*P; const bool block = deal.s != 0; if (namedT > 0) namedT -= dt; hudChatBottom = 0;
  if (!block) {
    const int listX = VW-padR-btn, chatX = listX-btn-4*P;
    if (hudButton("ui_list", "ui_list", {listX, m, btn, btn}, "blue")) dlg.open ? shut() : mainMenu();
    if (hudButton("ui_bubble", "ui_bubble", {chatX, m, btn, btn}, chatOpen ? "green" : "blue")) openChat(!chatOpen);
    int gemW = 66*P; { const string s = money(gems); const int gf = Gfx::width(s, P) > 52*P ? f : P; gemW = std::max(66*P, Gfx::width(s, gf)+30*P); R r{VW-padR-gemW, m+btn+3*P, gemW, 20*P}; if (click(r)) openStore(); gemCount(VW-padR, r.y, dt, true); }
    const int zy = m+btn+26*P;
    G.alpha(goal >= zMax ? 90 : 225); if (hudButton("ui_zoomIn", "ui_zoomIn", {VW-padR-2*zm-3*P, zy, zm, zm}, "blue")) setZoom(goal+1);
    G.alpha(goal <= zMin ? 90 : 225); if (hudButton("ui_zoomOut", "ui_zoomOut", {VW-padR-zm, zy, zm, zm}, "blue")) setZoom(goal-1);
    G.alpha(255);
    if (!local && ws.st != net::Client::Open) G.text("Connecting", padL, VH-60*P-padB, f, 0xf4c020);   // only when something is wrong
    // message box along the top, pulled open by the tab below it
    const int rightW = std::max(70*P, gemW+4*P), lw = std::max(90*P, VW-padL-padR-rightW-4*P), lh = 12*f, x = padL; struct Row { string s; int who; bool sys, me; string time; }; std::vector<Row> rows; double fresh = 0; const int tw = chatOpen && lw > 180*P ? 40*P : 0; const size_t from = chatOpen || logs.size() < 4 ? 0 : logs.size()-4;
    for (size_t i = 0; i < logs.size(); i++) { auto& l = logs[i]; l.age += dt; if (i < from || (!chatOpen && l.age > 8)) continue; fresh = std::max(fresh, 8-l.age); string h = l.who.empty() ? "" : "<"+l.who+"> "; auto w = Gfx::wrap(h+l.s, lw-14*P-tw, f); for (size_t k = 0; k < w.size(); k++) rows.push_back({w[k], k ? 0 : int(h.size()), l.who.empty(), l.me, k ? "" : l.time}); }
    int bottom = 0; if (chatOpen || !rows.empty()) { const int room = chatOpen ? std::max(4, (std::min(150*P, VH*42/100)-34*P)/lh) : 4, n = chatOpen ? room : std::min(room, int(rows.size())); int skip = std::max(0, int(rows.size())-n); R box{x, 3*P, lw, n*lh+9*P+(chatOpen ? 23*P : 0)}; const int a = chatOpen ? 255 : int(255*std::clamp(fresh*2, 0., 1.));
      if (chatOpen) { hot.push_back(box); if (over(box) && (mouse.wheel || std::fabs(mouse.wheelF) > 1e-4)) { const double step = std::fabs(mouse.wheelF) > 1e-4 ? mouse.wheelF : double(mouse.wheel); logY += int(std::lround(step)); mouse.wheel = 0; mouse.wheelF = 0; } logY = std::clamp(logY, 0, skip); skip -= logY; } G.alpha(a); G.panel("panel", box); G.alpha(255); int y = box.y+6*P;
      for (int i = skip; i < int(rows.size()) && i < skip+n; i++, y += lh) { auto& q = rows[i]; string head = q.s.substr(0, std::min<size_t>(q.who, q.s.size())), rest = q.s.substr(head.size()); const int tx = x+7*P; G.text(head, tx, y, f, q.me ? 0xffd76a : 0x9ce0ff, 0x181226, a); G.text(rest, tx+Gfx::width(head, f), y, f, q.sys ? 0xf8e8b0 : 0xffffff, 0x181226, a); if (tw && !q.time.empty()) G.text(q.time, x+lw-7*P-Gfx::width(q.time, f), y, f, 0xa8d0e0); }
      if (chatOpen) { const int iy = box.y+box.h-25*P;
#if defined(__APPLE__) && TARGET_OS_IPHONE
        const int kbW = 36*P; R in{x+5*P, iy, lw-58*P-kbW-3*P, 19*P}, kb{x+lw-53*P-kbW, iy, kbW, 19*P}, go{x+lw-50*P, iy, 45*P, 19*P};
        if (click(in)) setKbd(true);
#else
        R in{x+5*P, iy, lw-58*P, 19*P}, go{x+lw-50*P, iy, 45*P, 19*P}; click(in);
#endif
        G.panel("field", in); string s = typed; while (Gfx::width(s, f) > in.w-12*P) { size_t i = 0; ::next(s, i); s.erase(0, i); } G.text(typed.empty() ? "Type a message" : s, in.x+6*P, in.y+(in.h-7*f)/2, f, typed.empty() ? 0x8fb8c8 : 0xffffff); if (SDL_GetTicks64()/500%2) G.fill(in.x+6*P+(typed.empty() ? -2*f : Gfx::width(s, f)), in.y+5*P, f, in.h-10*P, 0xffffff);
#if defined(__APPLE__) && TARGET_OS_IPHONE
        if (textButton(kb, kbdOpen() ? "Hide" : "KB", kbdOpen() ? "red" : "panel", 0x101820, f)) setKbd(!kbdOpen());
#endif
        if (textButton(go, "Send", "blue", 0x143848, f)) { SDL_Event e{}; e.type = SDL_KEYDOWN; e.key.keysym.sym = SDLK_RETURN; SDL_PushEvent(&e); } }
      bottom = box.y+box.h-2*P; if (!chatOpen) bottom = int(bottom*std::clamp(fresh*2, 0., 1.)); }
    { const R& s = G.get("ui_handle"); R r{x+(lw-s.w*P)/2, bottom, s.w*P, 7*P}; spots["logHandle"] = r; if (click(r)) openChat(!chatOpen); G.panel("blue", r); hudChatBottom = r.y+r.h; }
    // on-screen controls; they make room for the inventory on narrow windows
    const int b = 34*P, py = VH-padB-b, need = std::min(VW-safeL-safeR-8*P, 10*21*P+75*P); if (!drawer || (VW-safeL-safeR)-need > 4*b+34*P) { auto pad = [&](const char* n, int px) { R r{px, py, b, b}; bool p = pressing(r), ft = fingerIn(r), on = p || ft; G.alpha(on ? 255 : 200); G.panel(on ? "blue" : "panel", r); const R& s = G.get(string("ui_")+n); const int k = P*3/2; G.draw(s, px+(b-s.w*k)/2, py+(b-s.h*k)/2+(on ? P : 0), s.w*k, s.h*k); G.alpha(255); return ft || (p && over(r)); }; pads.left = pad("aLeft", padL); pads.right = pad("aRight", padL+b+4*P); pads.up = pad("aUp", VW-padR-2*b-4*P); pads.fist = pad("iFist", VW-padR-b); } else pads.clear(); }
  else pads.clear();
  if (!block && quest.stage && !dlg.open && !chatOpen) { if (quest.stage == 5) quest.have = inv.count(quest.item) ? inv[quest.item] : 0; const bool full = quest.have >= quest.need; const string a = "Act "+std::to_string(quest.stage)+"/5", b = full ? "Back to the Ringmaster!" : questLine(), c = std::to_string(std::min(quest.have, quest.need))+"/"+std::to_string(quest.need); const int w = std::max(Gfx::width(b, f)+34*P, 96*P); R r{padL, hudChatBottom+4*P, w, 32*P}; hot.push_back(r); G.tint(quest.glow > 0 ? 255 : 235); G.panel(full ? "gold" : "panel", r); G.tint(255); const int z = 16*P+(quest.glow > .25 ? 2*P : 0); icon(quest.stage == 5 ? quest.item : CLOUD_RING, r.x+5*P, r.y+(r.h-z)/2, z);
    G.text(a, r.x+25*P, r.y+5*P, f, 0xffe45c); G.text(c, r.x+w-6*P-Gfx::width(c, f), r.y+5*P, f, 0xffffff); G.text(b, r.x+25*P, r.y+14*P, f, 0xffffff); const int bw = w-31*P; G.fill(r.x+25*P, r.y+24*P, bw, 3*P, 0x181226); G.fill(r.x+25*P, r.y+24*P, bw*std::min(quest.have, quest.need)/quest.need, 3*P, full ? 0x7cff5c : 0xffb428); }
  drawBag();
  // growth timer: tree under the mouse, else the one you stand in (or ATM timer)
  if (!block) { std::vector<std::pair<int,int>> cs; if (mouse.inside) { auto [wx, wy] = toWorld(mouse.x, mouse.y); cs.push_back({fdiv(wx), fdiv(wy)}); } cs.push_back({fdiv(pl.x), fdiv(pl.y-8)}); for (auto [i, j] : cs) { if (i<0 || i>=WW || j<0 || j>=WH) continue; int key = j*WW+i; auto t = trees.find(key); auto am = atms.find(key); if (t == trees.end() && am == atms.end()) continue; double left = t != trees.end() ? t->second.end-secs() : am->second-secs(), tot = t != trees.end() ? t->second.total : ATM_CD/1000.; string a = t != trees.end() ? string(item(t->second.k)->name)+" Tree" : "ATM", s = left > 0 ? clockS(int(std::ceil(left)))+" left" : t != trees.end() ? "Ready, punch to harvest" : "Ready, punch for 560 gems"; int w = std::max({64*P, Gfx::width(a, f), Gfx::width(s, f)})+12*P, h = 24*f+13*P; R r{std::clamp(int((i*T+16-camX)*S)-w/2, 3*P, std::max(3*P, VW-w-3*P)), std::max(3*P, int((j*T-camY-(i == fdiv(pl.x) && std::fabs(j*T+16-pl.y) < 40 ? 22 : 3))*S)-h), w, h}; G.panel("panel", r); G.center(a, r.x+w/2, r.y+5*P+f, f); G.center(s, r.x+w/2, r.y+5*P+13*f, f, 0xffe28a); int by = r.y+h-7*P; G.fill(r.x+6*P, by, w-12*P, 2*P, 0x0c1620); G.fill(r.x+6*P, by, int((w-12*P)*std::clamp(1-left/tot, 0., 1.)), 2*P, 0x4ee016); break; } }
}
static std::vector<std::pair<string, R>> storeCards; static R storeBuy{}, storeBack{};   // where things were drawn, for the self check
static const std::vector<COffer>& offers() { if (!catShop.empty()) return catShop; static std::vector<COffer> own; if (own.empty()) { loadCatalog(catalogJ()); own = catShop; } return own; }
static bool onShelf(const COffer& o) { return o.cat == shelf; }
static string dollars(int c) { char b[24]; snprintf(b, 24, "$%d.%02d", c/100, c%100); return b; }
static void drawStore(double dt) {
  const int P = G.P, f = G.small(), m = 6*P, padL = std::max(m, safeL+P), padR = std::max(m, safeR+P), padB = std::max(m, safeB), side = 62*P, gap = 5*P; hot.push_back({0,0,VW,VH}); G.fill(0, 0, VW, VH, 0x141c34, 165); storeCards.clear();
  const R box{padL, 12*P, VW-padL-padR-side-m, std::max(110*P, (VH-padB-12*P)*68/100)}, note{padL, box.y+box.h+m, box.w, VH-box.y-box.h-m-padB}; const COffer* sel = nullptr; for (auto& o : offers()) if (o.id == picked) sel = &o;
  // cards, two to a row like shop windows
  auto pcs = [](const COffer& o) { return o.all.size()+(o.seeds > 0) > 1 ? std::to_string(o.all.size()+(o.seeds > 0))+" kinds" : (o.item ? o.count : o.seeds) > 1 ? std::to_string(o.item ? o.count : o.seeds)+" pcs" : string(); }; auto pics = [](const COffer& o) { auto v = o.all; if (o.seeds || v.empty()) v.push_back(SEED+8); return v; };
  struct Card { string id, title, sub; int look; std::vector<int> art; const COffer* o; }; std::vector<Card> L; auto art = [](const string& s) { std::vector<int> v; auto was = shelf; shelf = s; for (auto& o : offers()) if (onShelf(o)) v.push_back(o.cents ? GEM : o.item ? o.item : SEED+8); shelf = was; return v; }; auto look = [](const COffer& o) { return o.gold ? 0 : o.cat == "one" ? 1 : 2; };
  static const std::vector<std::pair<string, string>> SHELVES = {{"gems","Gem Packs"},{"pack","Item Packs"},{"block","Blocks"},{"farm","Gem Blocks"},{"lock","Locks"},{"hair","Hair & Hats"},{"wear","Clothing"},{"one","Special Items"},{"pet","Pets"},{"fun","Doors & Fun"}}; string head = "Store"; for (auto& [id, name] : SHELVES) if (id == shelf) head = name;
  if (shelf.empty()) { int stars = 0; for (auto& o : offers()) if (o.star && ++stars < 3) L.push_back({o.id, o.title, "Featured", 0, pics(o), &o}); if (adPay) L.push_back({"?ad", "Watch a Video", "+"+money(adPay)+" gems", 0, {GEM}, nullptr}); L.push_back({"?gem", "Free Gems", "How to earn", 0, {GEM}, nullptr});
    for (auto& [id, name] : SHELVES) { auto a = art(id); const int n = int(a.size()); L.push_back({">"+id, name, std::to_string(n)+(n == 1 ? " item" : " items"), id == "one" ? 1 : id == "gems" ? 0 : 2, a, nullptr}); } }
  else for (auto& o : offers()) if (onShelf(o)) { if (o.cents) L.push_back({o.id, o.title, money(o.count)+" gems", 0, {GEM}, &o}); else L.push_back({o.id, o.title, pcs(o), look(o), pics(o), &o}); }
  std::erase_if(L, [](const Card& q) { return q.art.empty(); });   // a server that does not know a shelf yet
  G.panel("panel", box); { const R& h = G.get("ui_handle"); R r{box.x+(box.w-h.w*P)/2, box.y-h.h*P+2*P, h.w*P, h.h*P}; if (click(r)) store = false; G.draw(h, r.x, r.y, r.w, r.h); }
  G.text(head, box.x+8*P, box.y+8*P, P, 0xffe45c); { const string n = shelf.empty() ? "Pick a shelf" : std::to_string(L.size())+(L.size() == 1 ? " item" : " items"); G.text(n, box.x+box.w-8*P-Gfx::width(n, f), box.y+9*P, f, 0xc4e8f8); }
  R area{box.x+5*P, box.y+20*P, box.w-18*P, box.h-25*P}; const int cols = std::clamp((area.w+gap)/(122*P), 1, 3), cw = (area.w-(cols-1)*gap)/cols, ch = 52*P, total = (int(L.size())+cols-1)/cols*(ch+gap)-gap, far = std::max(0, total-area.h);
  static bool storeDragActive = false, storeDragging = false; static int storeDragStartY = 0;
  if (mouse.wheel || std::fabs(mouse.wheelF) > 1e-4) { const double step = std::fabs(mouse.wheelF) > 1e-4 ? mouse.wheelF : double(mouse.wheel); storeY -= int(std::lround(step*24*P)); mouse.wheel = 0; mouse.wheelF = 0; }
  R bar{box.x+box.w-11*P, area.y, 7*P, area.h}, barHit{bar.x-3*P, bar.y, bar.w+6*P, bar.h};
  if (mouse.down && in(area, mouse.px, mouse.py) && !same(mouse.owner, barHit)) { if (!storeDragActive) { storeDragActive = true; storeDragStartY = storeY; } if (far > 0 && std::abs(mouse.y-mouse.py) >= 3*P) { storeDragging = true; storeY = storeDragStartY-(mouse.y-mouse.py); } }
  { G.fill(bar.x, bar.y, bar.w, bar.h, 0x181226, 235); const int kh = far ? std::max(16*P, area.h*area.h/total) : area.h; if (pressing(barHit) && far) storeY = (mouse.y-bar.y-kh/2)*far/std::max(1, area.h-kh); storeY = std::clamp(storeY, 0, far); int ky = bar.y+(far ? storeY*(area.h-kh)/far : 0); G.fill(bar.x, ky, bar.w, kh, 0x9cdcf4); G.fill(bar.x+P, ky+P, bar.w-2*P, kh-2*P, 0x4a98c0); }
  static const char* SK[] = {"gold","crimson","card"}; static const unsigned LN[] = {0x4a2408, 0x38081c, 0x142038}; string go;
  // every card is the same: name and price on the left, the picture in its own frame on the right; one letter size for the whole shelf
  const int z = ch-12*P, tw = cw-z-17*P; int tf = f; for (int F : {P+P/4, P}) { bool ok = true; for (auto& q : L) { for (size_t a = 0; a < q.title.size() && ok;) { size_t e = std::min(q.title.find(' ', a), q.title.size()); ok = Gfx::width(q.title.substr(a, e-a), F) <= tw; a = e+1; } ok = ok && Gfx::wrap(q.title, tw, F).size() < 3; } if (ok) { tf = F; break; } }
  for (size_t i = 0; i < L.size(); i++) { const Card& q = L[i]; R r{area.x+int(i)%cols*(cw+gap), area.y+int(i)/cols*(ch+gap)-storeY, cw, ch}, seen; if (!SDL_IntersectRect(&r, &area, &seen)) continue; storeCards.push_back({q.id, seen}); if (click(seen) && !storeDragging) go = q.id; const bool on = q.id == picked;
    R clip{area.x-2*P, area.y, area.w+4*P, area.h}; SDL_RenderSetClipRect(G.r, &clip); if (on) { G.fill(r.x-2*P, r.y-P, r.w+4*P, r.h+2*P, 0xffffff); G.fill(r.x-P, r.y-2*P, r.w+2*P, r.h+4*P, 0xffffff); } G.tint(over(seen) ? 255 : 238); G.panel(SK[q.look], r); G.tint(255);
    const R a{r.x+r.w-z-6*P, r.y+6*P, z, z}; G.panel("field", a); const int n = std::min(4, int(q.art.size())), in = z-8*P;
    if (n == 1) { const int k = std::min(in, 32*P); icon(q.art[0], a.x+(z-k)/2, a.y+(z-k)/2, k); } else { const int k = 16*P, g = (in-2*k)/3, x0 = a.x+4*P+g, y0 = a.y+4*P+g; for (int c = 0; c < n; c++) icon(q.art[c], x0+(n == 3 && c == 2 ? (k+g)/2 : c%2*(k+g)), n == 2 ? a.y+(z-k)/2 : y0+c/2*(k+g), k); }
    int y = r.y+7*P; const auto lines = Gfx::wrap(q.title, tw, tf); for (auto& l : lines) { G.text(l, r.x+7*P, y, tf, 0xffffff, LN[q.look]); y += 10*tf; }
    const int py = r.y+r.h-14*P, x = r.x+7*P; if (!q.sub.empty() && (!q.o || lines.size() < 2)) G.text(q.sub, x, q.o ? y+P : r.y+r.h-13*P, f, q.look == 2 ? 0xd0ecfa : 0xfff0c8, LN[q.look]);
    if (q.o) { if (q.o->gear() && inv.count(q.o->item)) { const R& c = G.get("ui_check"); G.draw(c, x, py, c.w*P, c.h*P); G.text("Owned", x+14*P, py+2*P, f, 0xc8ff9c, LN[q.look]); } else if (q.o->cents) G.text(dollars(q.o->cents), x, py+P, P, 0xc8ff9c, LN[q.look]); else { const R& g = G.get("ui_gem"); const string s = money(q.o->price); G.draw(g, x-P, py-3*P, g.w*P, g.h*P); G.text(s, x+17*P, py, Gfx::width(s, P) > tw-17*P ? f : P, gems < q.o->price ? 0xffb4a4 : 0xffffff, LN[q.look]); } }
    SDL_RenderSetClipRect(G.r, nullptr); }
  // what the chosen thing is
  G.panel("panel", note); { struct Bit { string s; unsigned c; }; std::vector<Bit> T; const string how = "Breaking blocks and harvesting trees drops gems. Chandeliers and Sugarcane drop the most, and an ATM pays out once a day: "+std::to_string(ATM_GEMS)+" gems.";
    if (sel) { const int n = sel->all.size()+(sel->seeds > 0) > 1 ? 1 : sel->item ? sel->count : sel->seeds; T.push_back({sel->cents ? sel->title+": "+money(sel->count)+" gems for "+dollars(sel->cents) : (n > 1 ? std::to_string(n)+"x " : "")+sel->title, 0xffe45c}); T.push_back({sel->info, 0xffffff}); if (sel->gear() && inv.count(sel->item)) T.push_back({"You already own this item.", 0xb8ffa0}); else if (!sel->cents && gems < sel->price) T.push_back({"You need "+money(sel->price-gems)+" more gems for this.", 0xffa0a0}); }
    else if (picked == "?ad" && adPay) { T.push_back({"Watch a video, earn gems!", 0xffe45c}); T.push_back({"The video opens in your browser. Watch it to the end and "+money(adPay)+" gems arrive within a minute.", 0xffffff}); }
    else if (picked == "?gem") { T.push_back({"Earn free gems!", 0xffe45c}); T.push_back({how, 0xffffff}); }
    else { T.push_back({"Welcome to the Bonk Worlds Store!", 0xffe45c}); T.push_back({"Tap an item to learn more about it.", 0xffffff}); for (auto& o : offers()) if (o.star) { T.push_back({"FEATURED: "+o.title+". "+o.info, 0x90ff78}); break; } }
    int y = note.y+7*P, nx = note.x+8*P; if (sel && note.w > 150*P && note.h >= 34*P) { const R a{note.x+6*P, note.y+(note.h-std::min(note.h-12*P, 42*P))/2, std::min(note.h-12*P, 42*P), std::min(note.h-12*P, 42*P)}; G.panel("field", a); const int k = (a.w-8*P)/(16*P)*16*P, g = k ? k : 16*P; icon(sel->cents ? GEM : sel->item ? sel->item : pics(*sel)[0], a.x+(a.w-g)/2, a.y+(a.h-g)/2, g); nx += a.w+2*P; } SDL_RenderSetClipRect(G.r, &note); for (auto& t : T) { for (auto& l : Gfx::wrap(t.s, note.x+note.w-8*P-nx, f)) { G.text(l, nx, y, f, t.c); y += 12*f; } y += 2*f; } SDL_RenderSetClipRect(G.r, nullptr); }
  // right side: menu, chat, gems, Buy, Back
  const int rx = VW-padR-side, btn = 22*P; if (hudButton("ui_list", "ui_list", {VW-padR-btn, m, btn, btn}, "blue")) { store = false; mainMenu(); } if (hudButton("ui_bubble", "ui_bubble", {VW-padR-2*btn-4*P, m, btn, btn}, "blue")) { store = false; openChat(true); } gemCount(VW-padR, m+btn+4*P, dt, true);
  if (!mouse.down) { storeDragActive = false; storeDragging = false; }
  const bool own = sel && sel->gear() && inv.count(sel->item), able = sel && !own && gems >= sel->price; storeBuy = {rx, note.y, side, std::min(28*P, (note.h-gap)/2)}; storeBack = {rx, storeBuy.y+storeBuy.h+gap, side, storeBuy.h};
  if (picked == "?ad" && adPay) { if (textButton(storeBuy, "Watch", "green", 0x0c3408, f)) { const string at = string(useTls ? "https://" : "http://")+host+(port == (useTls ? "443" : "80") ? "" : ":"+port)+"/ads?u="+adId; toast(SDL_OpenURL(at.c_str()) == 0 ? "The video opened in your browser" : "Could not open the browser"); } }
  else if (textButton(storeBuy, "Buy", able ? "green" : "grey", able ? 0x0c3408 : 0x101820, f)) { if (able && sel->cents) { send(J::obj({{"t","pack"}, {"id",sel->id}})); toast("Opening the Steam payment window"); } else if (able) send(J::obj({{"t","buy"}, {"id",sel->id}, {"price",sel->price}})); else toast(!sel ? "Pick an item first" : own ? "You already own this item" : money(sel->price-gems)+" more gems needed"); }
  if (textButton(storeBack, "Back", "blue", 0x0c2430, f)) { if (shelf.empty()) store = false; else { shelf.clear(); picked.clear(); storeY = 0; } }
  if (!go.empty()) { if (go[0] == '>') { shelf = go.substr(1); picked.clear(); storeY = 0; } else picked = go; sfx("pick"); }
}
// ---------- trade: both offers hang at the top, the inventory stays open below ----------
static void drawDeal(double dt) {
  const int P = G.P, f = G.small(), c = 21*P, m = VW < 210*P ? P : 6*P, w = 4*c+9*P, h = c+22*P; deal.wait = std::max(0., deal.wait-dt); const bool ready2 = deal.wait <= 0 && !deal.ok[0];
  for (int k : {0, 1}) { R box{k ? VW-m-w : m, m, w, h}; hot.push_back(box); G.panel("panel", box); auto it = deal.items[k].begin(); for (int i = 0; i < World::TRADE_SLOTS; i++) { const bool full = it != deal.items[k].end(); const int n = full ? it->first : 0; R q{box.x+5*P+i*c, box.y+5*P, c, c}; drawCell(n, q.x, q.y, full ? it->second : 0, false, deal.ok[k] && full); if (full && over(q)) named(itemName(n)); if (!k) spots["teklif"+std::to_string(i)] = q; if (full) ++it;
      if (!k && deal.s == 1 && !amt.item && click(q)) { if (full) return deals("offer", J::obj({{"item",n}, {"n",0}})); if (tool != ITEM || !inv.count(held)) toast("Pick an item below first"); else return howMany(held, amt.OFFER); } }
    string t = k ? deal.name+(deal.ok[1] ? " accepted." : "'s offer.") : deal.ok[0] ? "You accepted." : "Put items here."; G.text(t, box.x+6*P, box.y+h-13*P, f, 0xf8e8b0); }
  if (deal.s == 1) { if (textButton({m, m+h+3*P, 50*P, 20*P}, "Cancel", "red", 0x3c0408, f)) return deals("cancel"); R y{VW-m-60*P, m+h+3*P, 60*P, 20*P}; if (deal.ok[0]) { if (textButton(y, "Go Back", "blue", 0x143848, f)) return deals("back"); } else if (textButton(y, "Accept", ready2 ? "green" : "grey", ready2 ? 0x0c3010 : 0x1c3440, f) && ready2) return deals("ok", J::obj({{"v",deal.v}})); return; }
  // last look before it happens
  hot.push_back({0,0,VW,VH}); G.fill(0, 0, VW, VH, 0x0c2430, 90); const int pw = std::min(230*P, VW-8*P), iw = pw-18*P, lines = std::max(1, int(deal.items[0].size()))+std::max(1, int(deal.items[1].size())); auto warn = Gfx::wrap("WARNING: Once both sides confirm, the items change hands and cannot be taken back.", iw, f); const int fixed = 26*P+2*18*P+int(warn.size())*12*f+4*P+2*22*P+8*P, row = std::min(18*P, (VH-6*P-fixed)/lines), ph = fixed+row*lines; R r{(VW-pw)/2, (VH-ph)/2, pw, ph}; G.panel("panel", r); int x = r.x+9*P, y = r.y+9*P; const int tf = std::max(1, P*3/2); G.text("Trade Confirmation", x, y, Gfx::width("Trade Confirmation", tf) > iw ? P : tf, 0xf4f8ff); y += 19*P;
  for (int k : {0, 1}) { G.text(k ? "You'll get:" : "You'll give:", x, y, P, k ? 0x50f040 : 0xff5050); y += 13*P; if (deal.items[k].empty()) { G.text("Nothing", x+20*P, y+row/2-7*f/2, f, 0xf8e8b0); y += row; } for (auto& [n, q] : deal.items[k]) { const int z = std::min(16*P, row-P); icon(n, x, y+(row-z)/2, z); const string t = "("+std::to_string(q)+") "+itemName(n); const int g = Gfx::width(t, P) > iw-20*P ? f : P; G.text(t, x+20*P, y+(row-7*g)/2, g, 0xf8e8b0); y += row; } y += 5*P; }
  y += 2*P; for (size_t i = 0; i < warn.size(); i++, y += 12*f) { size_t u = i ? 0 : 8; G.text(warn[i].substr(0, u), x, y, f, 0xff5050); G.text(warn[i].substr(u), x+Gfx::width(warn[i].substr(0, u), f)+(u ? f : 0), y, f, 0xf8e8b0); } y += 3*P;
  if (textButton({x, y, std::min(iw, 90*P), 19*P}, deal.ok[0] ? "Waiting for the other player" : "Do The Trade!", ready2 ? "blue" : "grey", 0x143848, f) && ready2) return deals("ok", J::obj({{"v",deal.v}})); if (textButton({x, y+22*P, 60*P, 19*P}, "Cancel", "blue", 0x143848, f)) return deals("cancel"); if (textButton({x+63*P, y+22*P, 60*P, 19*P}, "Change", "blue", 0x143848, f)) return deals("back"); }
static void drawAmt() {
  const int P = G.P, f = G.small(), top = inv.count(amt.item) ? inv[amt.item] : 0, pw = std::min(176*P, VW-10*P), tr = amt.what == amt.TRASH ? 14*P : 0, h = 92*P+tr; if (!top) { amt.item = 0; return; } amt.n = std::clamp(amt.n, 0, top); R q{(VW-pw)/2, (VH-h)/2, pw, h}; hot.push_back({0,0,VW,VH}); G.fill(0, 0, VW, VH, 0x0c2430, 110); G.panel("panel", q); const int x = q.x+8*P; int y = q.y+8*P; icon(amt.item, x, y, 16*P);
  G.text(string(amt.what == amt.TRASH ? "Recycle: " : amt.what == amt.DROP ? "Drop: " : "Offer: ")+itemName(amt.item), x+21*P, y+5*P, f); y += 21*P; if (tr) { G.text("Recycled items are gone for good.", x, y, f, 0xffa0a0); y += tr; } G.center(std::to_string(amt.n)+" / "+std::to_string(top), VW/2, y, P, 0xffe45c); y += 13*P; const int bw = (pw-16*P-12*P)/5, D[] = {-10, -1, 0, 1, 10}; for (int i = 0; i < 5; i++) if (textButton({x+i*(bw+3*P), y, bw, 19*P}, i == 2 ? "All" : (D[i] > 0 ? "+" : "")+std::to_string(D[i]), "blue", 0x143848, f)) amt.n = i == 2 ? top : std::clamp(amt.n+D[i], 0, top); y += 23*P;
  const int bb = (pw-19*P)/2; if (textButton({x, y, bb, 19*P}, amt.what == amt.TRASH ? "Recycle" : amt.what == amt.DROP ? "Drop" : "Add", amt.what == amt.TRASH ? "red" : "green", amt.what == amt.TRASH ? 0x3c0408 : 0x0c3010, f)) return sendAmt(); if (textButton({x+bb+3*P, y, bb, 19*P}, "Close", "blue", 0x143848, f)) amt.item = 0; }
static void saveForm() { J q = spotJ("gate", form.key); q.set("label", form.f[0]); q.set("id", form.f[1]); q.set("to", form.f[2]); q.set("open", form.pub); form.open = false; typing(); send(q); toast("Door updated"); }
static void drawForm() {
  const int P = G.P, f = G.small(), pw = std::min(210*P, VW-10*P), iw = pw-18*P; auto how = Gfx::wrap("For a door in this world, type its ID. For another world, type WORLD: or WORLD:ID.", iw, f); const int h = 24*P+3*32*P+int(how.size())*12*f+4*P+2*22*P+8*P;
  const int ry = kbdOpen() ? 2*P : std::max(2*P, (VH-h)/2);
  R r{(VW-pw)/2, ry, pw, h}; hot.push_back({0,0,VW,VH}); G.panel("panel", r); const int x = r.x+9*P; int y = r.y+8*P; icon(ENTRANCE, x, y-2*P, 16*P); G.text("Entrance Door", x+21*P, y+3*P, P);
#if defined(__APPLE__) && TARGET_OS_IPHONE
  if (textButton({x+iw-50*P, y-2*P, 50*P, 16*P}, kbdOpen() ? "Hide KB" : "Keyboard", kbdOpen() ? "red" : "blue", kbdOpen() ? 0x3c0408 : 0x143848, f)) setKbd(!kbdOpen());
#endif
  y += 19*P;
  const char* L[] = {"Label", "Door ID", "Destination"}; for (int i = 0; i < 3; i++) { G.text(L[i], x, y, f, 0xf8e8b0); y += 10*P; R in{x, y, iw, 18*P}; spots["form"+std::to_string(i)] = in; if (click(in)) { form.cur = i; setKbd(true); } G.panel("field", in); string s = form.f[i]; while (Gfx::width(s, f) > iw-12*P) { size_t k = 0; ::next(s, k); s.erase(0, k); } G.text(s, x+6*P, y+9*P-7*f/2, f); if (i == form.cur && SDL_GetTicks64()/500%2) G.fill(x+6*P+Gfx::width(s, f), y+4*P, f, 10*P, 0xffffff); y += 22*P; }
  for (auto& l : how) { G.text(l, x, y, f, 0xc4e8f8); y += 12*f; } y += 3*P; if (textButton({x, y, iw, 18*P}, form.pub ? "Open to everyone" : "Only for people on the lock", form.pub ? "green" : "red", form.pub ? 0x0c3010 : 0x3c0408, f)) form.pub = !form.pub; y += 21*P; const int bb = (iw-3*P)/2; if (textButton({x, y, bb, 19*P}, "Save", "blue", 0x143848, f)) return saveForm(); if (textButton({x+bb+3*P, y, bb, 19*P}, "Close", "blue", 0x143848, f)) { form.open = false; typing(); } }
static void openOptions() {
  std::vector<Button> b = {
    {snd.mute ? "Sound: Off" : "Sound: On", [] { snd.mute = !snd.mute; conf.set("mute", snd.mute); saveConf(); shut(); openOptions(); }},
    {pl.flag == "az" ? "Flag: Azerbaijan (AZ)" : "Flag: Turkey (TR)", [] { pl.flag = pl.flag == "tr" ? "az" : "tr"; conf.set("flag", pl.flag); saveConf(); if (local || ws.st == net::Client::Open) send(J::obj({{"t","flag"}, {"flag",pl.flag}})); shut(); openOptions(); }},
  };
#if !(defined(__APPLE__) && TARGET_OS_IPHONE)
  b.push_back({(SDL_GetWindowFlags(win)&SDL_WINDOW_FULLSCREEN_DESKTOP) ? "Windowed Mode" : "Fullscreen Mode", [] { SDL_SetWindowFullscreen(win, SDL_GetWindowFlags(win)&SDL_WINDOW_FULLSCREEN_DESKTOP ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP); shut(); openOptions(); }});
#endif
  if (!account.empty() && !steam.on) b.push_back({"Log Out ("+account+")", [] { shut(); send(J::obj({{"t","logout"}, {"token",conf["token"].s}, {"session",conf["session"].s}})); conf.set("session", ""); conf.set("guest", true); saveConf(); }});
  b.push_back({"Done", shut});
  dialog("Options", "Adjust sound effects, flag badge and display settings.", std::move(b));
}
static void openAbout() {
  dialog("About Bonk Worlds", "Bonk Worlds (Build "+std::to_string(UNDERLANDS_BUILD)+") - Build, splice seeds, unlock mythic gear, trade items and explore worlds with friends. Use WASD/Arrows or on-screen touch pads to move, punch to break blocks, and tap to place items.", {{"OK", shut}});
}
static void openLogin() {
  titleOpen = false; loginUi.open = true; loginUi.err.clear(); loginUi.busy = 0; loginUi.pendingGuest = loginUi.pendingAuth = false;
  loginUi.f[0] = conf["guestName"].s.empty() ? "Player" : conf["guestName"].s;
  loginUi.f[1] = conf["acc"].s; loginUi.f[2].clear();
  loginUi.useAcc = (!conf["session"].s.empty() || !account.empty()) && !conf["guest"].yes();
  loginUi.cur = loginUi.useAcc ? (loginUi.f[1].empty() ? 1 : 2) : 0;
#if defined(__APPLE__) && TARGET_OS_IPHONE
  setKbd(false);
#else
  typing();
#endif
}
static void connectLogin() {
  if (loginUi.busy > secs()) return;
  loginUi.err.clear();
  if (!loginUi.useAcc) {
    string gn = World::clean(loginUi.f[0], 16);
    if (gn.empty()) gn = "Guest";
    conf.set("guestName", gn); conf.set("guest", true); saveConf();
    if (local) {
      pl.name = gn; local->handle(1, J::obj({{"t","nick"}, {"name",gn}})); flushLocal();
      loginUi.open = false; enteredGame = true; showLobby(); return;
    }
    if (!account.empty()) {
      send(J::obj({{"t","logout"}, {"token",conf["token"].s}, {"session",conf["session"].s}}));
      conf.set("session", ""); saveConf();
      loginUi.pendingGuest = true; loginUi.busy = secs()+12; return;
    }
    if (ws.st == net::Client::Open) {
      pl.name = gn; send(J::obj({{"t","nick"}, {"name",gn}}));
      loginUi.open = false; enteredGame = true; showLobby(); return;
    }
    if (ws.st == net::Client::Closed) ws.start(host, port, useTls);
    loginUi.pendingGuest = true; loginUi.busy = secs()+12; return;
  }
  const string &n = loginUi.f[1], &p = loginUi.f[2];
  if (local) { loginUi.err = "Accounts require an online server. Uncheck to play offline."; return; }
  if (!account.empty() && account == n && p.empty() && !conf["session"].s.empty()) {
    loginUi.open = false; enteredGame = true; showLobby(); return;
  }
  if (n.size() < 3) { loginUi.err = "Account names have 3 to 16 characters"; sfx("no"); return; }
  if (p.size() < 8) { loginUi.err = "Passwords have at least 8 characters"; sfx("no"); return; }
  loginUi.busy = secs()+12;
  if (ws.st == net::Client::Open) {
    if (!hasAccounts) { loginUi.busy = 0; loginUi.err = "Server cannot verify accounts right now"; return; }
    send(J::obj({{"t","login"}, {"name",n}, {"pass",p}}));
  } else {
    loginUi.pendingAuth = true;
    if (ws.st == net::Client::Closed) ws.start(host, port, useTls);
  }
}
static void loginKey(SDL_Keycode k, bool cmd) {
  string& o = loginUi.f[loginUi.cur];
  if (k == SDLK_ESCAPE) { loginUi.open = false; titleOpen = true; setKbd(false); }
  else if (k == SDLK_TAB || k == SDLK_DOWN) {
    if (loginUi.cur == 0) { loginUi.useAcc = true; loginUi.cur = 1; }
    else if (loginUi.cur == 1) { loginUi.useAcc = true; loginUi.cur = 2; }
    else loginUi.cur = 0;
  } else if (k == SDLK_UP) {
    if (loginUi.cur == 2) loginUi.cur = 1;
    else if (loginUi.cur == 1) loginUi.cur = 0;
    else { loginUi.useAcc = true; loginUi.cur = 2; }
  } else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) {
    if (loginUi.useAcc && loginUi.cur == 1 && loginUi.f[2].empty()) loginUi.cur = 2;
    else connectLogin();
  } else if (k == SDLK_BACKSPACE) { while (!o.empty() && (o.back()&0xC0) == 0x80) o.pop_back(); if (!o.empty()) o.pop_back(); if (cmd) o.clear(); loginUi.err.clear(); }
}
static void loginText(const string& s) {
  string& o = loginUi.f[loginUi.cur];
  for (size_t i = 0; i < s.size();) {
    string one; const unsigned c = ::next(s, i);
    if (c < 32 || c == 127 || c == 0xFFFD || (loginUi.cur <= 1 && !(c < 128 && isalnum(int(c))))) continue;
    utf8(one, c);
    if (o.size()+one.size() <= (loginUi.cur == 2 ? 64u : 16u)) o += one;
  }
  loginUi.err.clear();
}
static void drawTitle() {
  const int P = G.P, padL = std::max(8*P, safeL+P), padR = std::max(8*P, safeR+P);
  hot.push_back({0,0,VW,VH});
  int y = std::max(8*P, VH/10);
  { const R& l = skySpr["logo"]; const int k = std::max(1, std::min((VW-padL-padR-12*P)/l.w, VH*29/100/l.h)); drawSkySpr(l, (VW-l.w*k)/2, y+int(sin(secs()*1.6)*P*1.2), k); y += l.h*k+12*P; }
  const int bf = VW >= 240*P && VH >= 165*P ? P*3/2 : P;
  const int w1 = std::min(148*P, VW-padL-padR-12*P), w2 = std::min(124*P, w1-14*P), w3 = std::min(112*P, w2-8*P);
  const int bh = std::min(25*P, std::max(18*P, (VH-y-12*P)/4)), gap = std::min(6*P, std::max(3*P, bh/5));
  if (textButton({(VW-w1)/2, y, w1, bh}, "Play Online", "blue", 0x103048, bf)) {
    if (steam.on && !local) { titleOpen = false; enteredGame = true; showLobby(); }
    else openLogin();
  } y += bh+gap;
  if (textButton({(VW-w2)/2, y, w2, bh}, "Options", "blue", 0x103048, bf)) openOptions();
  y += bh+gap;
  if (textButton({(VW-w3)/2, y, w3, bh}, "About", "blue", 0x103048, bf)) openAbout();
}
static void drawLogin() {
  if (loginUi.busy > 0 && secs() >= loginUi.busy) {
    loginUi.busy = 0; loginUi.pendingGuest = loginUi.pendingAuth = false;
    loginUi.err = "Could not connect to server. Check connection or try again.";
  }
  const int P = G.P, f = G.small(), padL = std::max(10*P, safeL+P), padR = std::max(10*P, safeR+P), padB = std::max(8*P, safeB);
  const int pw = std::min(340*P, VW-padL-padR), x0 = (VW-pw)/2, bf = pw >= 250*P ? P*3/2 : P;
  const bool busy = loginUi.busy > secs();
  hot.push_back({0,0,VW,VH});
  G.fill(0, 0, VW, VH, 0x0b2d3f, 212);
  int y = kbdOpen() ? 4*P : std::max(10*P, VH/10);
#if defined(__APPLE__) && TARGET_OS_IPHONE
  if (textButton({VW-padR-52*P, 5*P, 52*P, 15*P}, kbdOpen() ? "Hide KB" : "Keyboard", kbdOpen() ? "red" : "blue", kbdOpen() ? 0x3c0408 : 0x143848, f)) setKbd(!kbdOpen());
#endif
  auto drawField = [&](const string& id, int idx, const R& box, bool masked, bool activeCol) {
    spots[id] = box;
    if (click(box)) { if (idx >= 1) loginUi.useAcc = true; loginUi.cur = idx; setKbd(true); }
    G.fill(box.x, box.y, box.w, box.h, loginUi.cur == idx && activeCol ? 0x9cdcf4 : activeCol ? 0x7098ac : 0x486070, activeCol ? 230 : 120);
    G.fill(box.x+P, box.y+P, box.w-2*P, box.h-2*P, 0x0c2b3c, activeCol ? 225 : 155);
    string s = masked ? string(loginUi.f[idx].size(), '*') : loginUi.f[idx];
    while (Gfx::width(s, f) > box.w-10*P) s.erase(0, 1);
    G.text(s, box.x+5*P, box.y+(box.h-7*f)/2, f, activeCol ? 0xffffff : 0x8ea8b8);
    if (idx == loginUi.cur && activeCol && SDL_GetTicks64()/500%2)
      G.fill(box.x+5*P+Gfx::width(s, f), box.y+4*P, f, box.h-8*P, 0xffffff);
  };
  const int gap = 12*P, leftW = (pw-gap)/2, rx = x0+leftW+gap, rightW = pw-leftW-gap;
  const int fh = 18*P;
  // Left column: Guest Name
  { const int lw = Gfx::width("Name:", P)+4*P;
    G.text("Name:", x0, y+(fh-7*P)/2, P, 0xffffff);
    drawField("login0", 0, {x0+lw, y, std::max(54*P, leftW-lw), fh}, false, true); }
  // Right column: Checkbox + Account + Password
  { R chk{rx, y, 16*P, 16*P};
    R chkRow{rx, y, rightW, 18*P};
    spots["login_chk"] = chkRow;
    if (click(chkRow)) { loginUi.useAcc = !loginUi.useAcc; loginUi.cur = loginUi.useAcc ? (loginUi.f[1].empty() ? 1 : 2) : 0; loginUi.err.clear(); }
    G.fill(chk.x, chk.y, chk.w, chk.h, 0x70b8f0, 235);
    G.fill(chk.x+P, chk.y+P, chk.w-2*P, chk.h-2*P, 0x0b2638, 240);
    if (loginUi.useAcc) { const R& c = G.get("ui_check"); G.draw(c, chk.x+2*P, chk.y+2*P, chk.w-4*P, chk.h-4*P); }
    const int tx = chk.x+chk.w+6*P, ty = y+(16*P-7*f)/2;
    const string p1 = "I have an "; G.text(p1, tx, ty, f, 0xffffff); G.text("Account", tx+Gfx::width(p1, f), ty, f, 0xfff090);
  }
  int ry = y+22*P;
  { const int lw = std::max(Gfx::width("Account:", f), Gfx::width("Password:", f))+5*P;
    const int fw = std::max(54*P, rightW-lw);
    G.text("Account:", rx+lw-Gfx::width("Account:", f)-4*P, ry+(fh-7*f)/2, f, loginUi.useAcc ? 0xe0f0f8 : 0x7a94a4);
    drawField("login1", 1, {rx+lw, ry, fw, fh}, false, loginUi.useAcc); ry += fh+5*P;
    G.text("Password:", rx+lw-Gfx::width("Password:", f)-4*P, ry+(fh-7*f)/2, f, loginUi.useAcc ? 0xe0f0f8 : 0x7a94a4);
    drawField("login2", 2, {rx+lw, ry, fw, fh}, true, loginUi.useAcc); ry += fh+8*P; }
  y = ry;
  const int bh = 25*P, by = VH-bh-padB;
  if (y < by-14*P) {
    for (auto& l : Gfx::wrap("Enter your name, then click Connect to go online.", pw, f)) { G.text(l, x0, y, f, 0xffffff); y += 11*f; }
    y += 5*P;
    for (auto& l : Gfx::wrap("An optional Account lets you play on multiple devices without losing your stuff. To get one, Connect without one, then choose Register from the Pause Menu or World Lobby. It's free!", pw, f)) { if (y+10*f > by-14*P) break; G.text(l, x0, y, f, 0xf8e8b0); y += 11*f; }
  }
  const string st = !loginUi.err.empty() ? loginUi.err : busy ? "Connecting..." : !account.empty() && loginUi.useAcc ? "Signed in as "+account : "";
  if (!st.empty()) G.center(st, VW/2, std::min(y+4*P, by-13*P), f, !loginUi.err.empty() ? 0xff9898 : 0x8be46c);
  const int bw = std::min(118*P, (pw-18*P)/2);
  if (textButton({x0, by, bw, bh}, "Back", "blue", 0x103048, bf)) { loginUi.open = false; loginUi.busy = 0; loginUi.pendingGuest = loginUi.pendingAuth = false; titleOpen = true; setKbd(false); }
  if (textButton({x0+pw-bw, by, bw, bh}, busy ? "Connecting..." : "Connect", busy ? "grey" : "blue", 0x103048, bf)) connectLogin();
}
static void openAcct(bool fresh) { acnt.open = true; acnt.fresh = fresh; acnt.err.clear(); acnt.busy = 0; for (auto& q : acnt.f) q.clear(); acnt.f[0] = fresh ? "" : conf["acc"].s; acnt.cur = acnt.f[0].empty() ? 0 : 1; typing(); }
static void shutAcct() { acnt.open = false; for (auto& q : acnt.f) q.clear(); conf.set("guest", true); saveConf(); typing(); }
static void saveAcct() {
  if (acnt.busy > secs()) return; const string &n = acnt.f[0], &p = acnt.f[1]; acnt.err = n.size() < 3 ? "Names have 3 to 16 characters" : p.size() < 8 ? "Passwords have at least 8 characters" : acnt.fresh && p != acnt.f[2] ? "The two passwords are different" : ""; if (!acnt.err.empty()) return;
  if (local || !hasAccounts || ws.st != net::Client::Open) { acnt.err = "The server cannot be reached right now"; return; } acnt.busy = secs()+12; send(J::obj({{"t",acnt.fresh ? "register" : "login"}, {"name",n}, {"pass",p}})); }
static void drawAcct() {
  const int P = G.P, f = G.small(), n = acnt.fresh ? 3 : 2, pw = std::min(210*P, VW-10*P), iw = pw-18*P; const bool busy = acnt.busy > secs(); auto how = Gfx::wrap(!acnt.err.empty() ? acnt.err : busy ? "One moment..." : acnt.fresh ? "Your level, gems and items as a guest move into the new account. Pick a password you do not use anywhere else." : "Log in to play with your own name, level and items on any computer.", iw, f);
  const int h = 27*P+n*32*P+int(how.size())*12*f+6*P+3*22*P+6*P, ry = kbdOpen() ? 2*P : std::max(2*P, (VH-h)/2); R r{(VW-pw)/2, ry, pw, h}; hot.push_back({0,0,VW,VH}); G.fill(0, 0, VW, VH, 0x062634, 120); G.panel("panel", r); const int x = r.x+9*P; int y = r.y+9*P; G.text(acnt.fresh ? "Register" : "Log In", x, y, std::max(1, P*3/2), 0xffe45c);
#if defined(__APPLE__) && TARGET_OS_IPHONE
  if (textButton({x+iw-50*P, y-2*P, 50*P, 16*P}, kbdOpen() ? "Hide KB" : "Keyboard", kbdOpen() ? "red" : "blue", kbdOpen() ? 0x3c0408 : 0x143848, f)) setKbd(!kbdOpen());
#endif
  y += 18*P;
  const char* L[] = {"Name", "Password", "Password again"}; for (int i = 0; i < n; i++) { G.text(L[i], x, y, f, 0xf8e8b0); y += 10*P; R in{x, y, iw, 18*P}; spots["acnt"+std::to_string(i)] = in; if (click(in)) { acnt.cur = i; setKbd(true); } G.panel("field", in); string s = i ? string(acnt.f[i].size(), '*') : acnt.f[i]; while (Gfx::width(s, f) > iw-12*P) s.erase(0, 1); G.text(s, x+6*P, y+9*P-7*f/2, f); if (i == acnt.cur && SDL_GetTicks64()/500%2) G.fill(x+6*P+Gfx::width(s, f), y+4*P, f, 10*P, 0xffffff); y += 22*P; }
  for (auto& l : how) { G.text(l, x, y, f, acnt.err.empty() ? 0xc4e8f8 : 0xffa0a0); y += 12*f; } y += 6*P;
  if (textButton({x, y, iw, 19*P}, acnt.fresh ? "Create Account" : "Log In Now", busy ? "grey" : "green", busy ? 0x1c3440 : 0x0c3010, f)) return saveAcct(); y += 22*P; if (textButton({x, y, iw, 19*P}, acnt.fresh ? "I already have an account" : "I need an account", "blue", 0x143848, f)) { const string keep = acnt.f[0]; openAcct(!acnt.fresh); if (!keep.empty()) { acnt.f[0] = keep; acnt.cur = 1; } return; } y += 22*P;
  if (textButton({x, y, iw, 19*P}, "Play as Guest", "blue", 0x143848, f)) shutAcct(); }
static void acntKey(SDL_Keycode k, bool cmd) { string& o = acnt.f[acnt.cur]; const int n = acnt.fresh ? 3 : 2; if (k == SDLK_ESCAPE) shutAcct(); else if (k == SDLK_TAB || k == SDLK_DOWN) acnt.cur = (acnt.cur+1)%n; else if (k == SDLK_UP) acnt.cur = (acnt.cur+n-1)%n; else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) { if (acnt.cur+1 < n && acnt.f[acnt.cur+1].empty()) acnt.cur++; else saveAcct(); } else if (k == SDLK_BACKSPACE) { while (!o.empty() && (o.back()&0xC0) == 0x80) o.pop_back(); if (!o.empty()) o.pop_back(); if (cmd) o.clear(); } }
static void acntText(const string& s) { string& o = acnt.f[acnt.cur]; for (size_t i = 0; i < s.size();) { string one; const unsigned c = ::next(s, i); if (c < 32 || c == 127 || c == 0xFFFD || (!acnt.cur && !(c < 128 && isalnum(int(c))))) continue; utf8(one, c); if (o.size()+one.size() <= (acnt.cur ? 64u : 16u)) o += one; } acnt.err.clear(); }
static void goBack() { if (!cameFrom.empty()) return enter(cameFrom); worldsOpen = false; enteredGame = false; if (steam.on) titleOpen = true; else openLogin(); }
static void drawWorlds() {
  static int show = 0; const int P = G.P, f = G.small(), m = 7*P, padL = std::max(m, safeL+P), padR = std::max(m, safeR+P), padB = std::max(m, safeB); hot.push_back({0,0,VW,VH}); G.fill(0, 0, VW, VH, 0x062634, 150); if (secs()-lobbyT > 5 && (local || ws.st == net::Client::Open)) { lobbyT = secs(); send(J::obj({{"t","lobby"}})); }
  const int bh = 32*P, by = VH-bh-padB, bf = (VW-padL-padR) >= 240*P ? 2*P : P; int y = 5*P;
  { const R& l = skySpr["logo"]; const int k = std::max(1, std::min((VW-padL-padR-12*P)/l.w, VH*23/100/l.h)); drawSkySpr(l, (VW-l.w*k)/2, y+int(sin(secs()*1.6)*P), k); y += l.h*k+5*P; }
  if (by-y > 115*P) { std::vector<std::pair<string, unsigned>> L; for (auto& l : logs) for (auto& q : Gfx::wrap(l.who.empty() ? l.s : "<"+l.who+"> "+l.s, VW-padL-padR-16*P, f)) L.push_back({q, l.who.empty() ? 0xf8e8b0 : 0xffffff}); if (L.empty()) L.push_back({"Welcome to Bonk Worlds! Pick a world below or type a name to create your own.", 0xf8e8b0}); if (L.size() > 3) L.erase(L.begin(), L.end()-3); R b{padL, y, VW-padL-padR, 3*12*f+9*P}; G.panel("panel", b); for (size_t i = 0; i < L.size(); i++) G.text(L[i].first, b.x+8*P, b.y+6*P+int(i)*12*f, f, L[i].second); y += b.h+6*P; }
  G.center("Enter a unique name to create a world", VW/2, y, f); y += 12*P;
  { const int lw = Gfx::width("World Name:", P)+4*P;
#if defined(__APPLE__) && TARGET_OS_IPHONE
    const int kbW = 54*P; R in{padL+lw, y, VW-padL-padR-lw-kbW-4*P, 21*P}, kb{VW-padR-kbW, y, kbW, 21*P};
    if (click(in)) setKbd(true);
#else
    R in{padL+lw, y, VW-padL-padR-lw, 21*P}; click(in);
#endif
    G.text("World Name:", padL, y+11*P-7*P/2, P); G.fill(in.x, in.y, in.w, in.h, 0x8cb4c4, 170); G.fill(in.x, in.y, in.w, P, 0x2c4c5c, 200); G.text(typed, in.x+6*P, y+11*P-7*P/2, P); if (SDL_GetTicks64()/500%2) G.fill(in.x+6*P+Gfx::width(typed, P)+(typed.empty() ? 0 : P/2), y+5*P, P, 11*P, 0xffffff);
#if defined(__APPLE__) && TARGET_OS_IPHONE
    if (textButton(kb, kbdOpen() ? "Hide KB" : "Keyboard", kbdOpen() ? "red" : "blue", kbdOpen() ? 0x3c0408 : 0x143848, f)) setKbd(!kbdOpen());
#endif
    y += 28*P; }
  // busy worlds are purple and big, the ones you know are grey
  struct Tag { string s, go; int f; unsigned c; }; std::vector<Tag> A{{show ? "Showing: My Worlds" : "Showing: Random Worlds", "", P, 0x8c3ca8}}; std::set<string> seen; auto title = [](const string& n, int c) { return c ? n+" ("+std::to_string(c)+")" : n; };
  for (auto& e : lobby) { const int c = e["c"].i(); if (show ? !e["m"].yes() : e["n"].s == "START" || (e["m"].yes() && !c)) continue; if (seen.insert(e["n"].s).second) A.push_back({title(e["n"].s, c), e["n"].s, c > 1 ? P : f, 0x8c3ca8}); }
  if (!show) { for (auto& q : conf["recent"].a) if (q.s != "START" && seen.insert(q.s).second) A.push_back({q.s, q.s, f, 0x6c8494}); for (auto& e : lobby) if (e["m"].yes() && seen.insert(e["n"].s).second) A.push_back({title(e["n"].s, e["c"].i()), e["n"].s, f, 0x6c8494}); int c = 0; for (auto& e : lobby) if (e["n"].s == "START") c = e["c"].i(); A.push_back({title("START", c), "START", VW >= 260*P ? P*3/2 : P, 0x8c3ca8}); }
  else if (A.size() == 1) G.text("Place a World Lock in a world to make it yours.", padL, y+24*P, f, 0xf8e8b0);
  const int end = by-20*P; int x = padL, row = 0; string go; bool flip = false; for (size_t i = 0; i < A.size(); i++) { const Tag& q = A[i]; const int w = Gfx::width(q.s, q.f)+8*P, h = 9*q.f+5*P; if (x > padL && x+w > VW-padR) { x = padL; y += row+5*P; row = 0; } if (y+h > end) { if (q.go != "START") continue; x = padL; y = end-h; } R r{x, y+(q.go.empty() ? 0 : int(i*7%3)*P), w, h}; spots["tag:"+q.go] = r; if (click(r)) { if (q.go.empty()) flip = true; else go = q.go; }
    const bool on = over(r); G.fill(r.x-P, r.y+P, r.w+2*P, r.h-2*P, q.c, on ? 200 : 110); G.fill(r.x, r.y, r.w, r.h, q.c, on ? 255 : 205); G.center(q.s, r.x+w/2, r.y+(h-7*q.f)/2, q.f); x += w+9*P; row = std::max(row, h+2*P); }
  if (flip) show = !show;
  string who = pl.name; if (level) who += "   Lv "+std::to_string(level)+"   "+money(gems)+" gems"; G.text(who, padL, by-12*P, f, 0xffe45c); int right = VW-padR; if (!steam.on) { const char* w = account.empty() ? "Log In" : "Log Out"; const int bw = Gfx::width(w, f)+12*P; right -= bw+5*P; if (textButton({right+5*P, by-17*P, bw, 15*P}, w, account.empty() ? "green" : "blue", account.empty() ? 0x0c3010 : 0x143848, f)) { if (!account.empty()) return dialog("Log Out", "Your account stays on the server. You continue as a guest until you log in again.", {{"Log Out Now", [] { shut(); send(J::obj({{"t","logout"}, {"token",conf["token"].s}, {"session",conf["session"].s}})); conf.set("session", ""); conf.set("guest", true); saveConf(); }}, {"Stay", shut}}); if (local) toast("Accounts need a connection to the server"); else if (hasAccounts) return openAcct(conf["acc"].s.empty()); else serverOld(); } if (account.empty() && hasAccounts && !local) { const int rw = Gfx::width("Register", f)+12*P; right -= rw+4*P; if (textButton({right+4*P, by-17*P, rw, 15*P}, "Register", "green", 0x0c3010, f)) return openAcct(true); } } const string st = local ? "Playing offline" : ws.st == net::Client::Open ? steam.on ? "Online with Steam" : "Online" : "Connecting"; if (const int sx = right-Gfx::width(st, f); sx > padL+Gfx::width(who, f)+6*P) G.text(st, sx, by-12*P, f, local ? 0xc0ccd8 : 0x8be46c);
  const int bw = std::min(Gfx::width("Enter World", bf)+20*P, VW-padL-padR-56*P); if (textButton({padL, by, std::max(50*P, bw/2), bh}, "Back", "steel", 0x0c2430, bf)) return goBack(); if (textButton({VW-padR-bw, by, bw, bh}, "Enter World", "steel", 0x0c2430, bf)) return enter(typed); if (!go.empty()) enter(go);
}
// what a wrench on yourself shows
static void drawProfile() {
  const int P = G.P, f = G.small(), w = std::min(VW-10*P, 300*P), iw = w-20*P, lh = 12*f; const unsigned SAND = 0xf8e8b0, WHITE = 0xffffff, GREEN = 0x50f040; struct Bit { string s; unsigned c; }; struct Row { std::vector<Bit> b; int icon = 0; bool gap = false; }; std::vector<Row> R1;
  auto dur = [](double s) { char b[48]; if (s >= 86400) snprintf(b, 48, "%dd %dh %dm", int(s/86400), int(s/3600)%24, int(s/60)%60); else if (s >= 3600) snprintf(b, 48, "%dh %dm", int(s/3600), int(s/60)%60); else snprintf(b, 48, "%dm %ds", int(s/60), int(s)%60); return string(b); };
  std::vector<Row> fx; if (const int k = pl.worn("back"); isWings(k)) fx.push_back({{{itemName(k)+": ", WHITE}, {"double jump", SAND}}, k}); if (const int k = pl.worn("hand"); k) { const auto* c = citem(k); const int n = c ? c->power : 1; if (n > 1) fx.push_back({{{itemName(k)+": ", WHITE}, {"breaks blocks "+std::to_string(n)+"x faster", SAND}}, k}); } if (const int k = pl.worn("ring"); k) fx.push_back({{{itemName(k)+": ", WHITE}, {k == CLOUD_RING ? "stand on a cloud" : k == GEMINI_RING ? "a twin beside you" : k == WIND_RING ? "run faster" : k == FORTUNE_RING ? "extra gems" : "stronger punches", SAND}}, k}); if (const int k = pl.worn("pet"); k) fx.push_back({{{itemName(k)+": ", WHITE}, {"your pet follows you", SAND}}, k});
  const double gone = secs()-meInfo.at; if (meInfo.played >= 0 && meInfo.mute/1000 > gone) fx.push_back({{{"Muted ", 0xff8080}, {"("+dur(meInfo.mute/1000-gone)+" left)", SAND}}, QWRENCH}); if (pl.hidden) fx.push_back({{{"Invisible: ", 0x7cf0ff}, {"nobody can see you", SAND}}, QWRENCH}); if (noclip) fx.push_back({{{"Noclip: ", 0x7cf0ff}, {"you fly through blocks", SAND}}, QWRENCH});
  if (!fx.empty()) { R1.push_back({{{"Active effects:", WHITE}}, 0, true}); for (auto& q : fx) R1.push_back(q); }
  int kinds = 0, all = 0; for (auto& q : inv) { kinds++; all += q.second; } R1.push_back({{{"Your backpack holds ", SAND}, {std::to_string(kinds), WHITE}, {" kinds of items, ", SAND}, {money(all), WHITE}, {" in total.", SAND}}, 0, true});
  R1.push_back({{{"Gems: ", SAND}, {money(gems), WHITE}}}); const int n = int(others.size())+1; R1.push_back({{{"Current world: ", SAND}, {worldName, WHITE}, {" ("+std::to_string(fdiv(pl.x)+1)+", "+std::to_string(fdiv(pl.y-1)+1)+") ("+std::to_string(n)+(n == 1 ? " person)" : " people)"), SAND}}});
  if (owner.empty()) R1.push_back({{{"This world has no owner.", SAND}}}); else if (mine) R1.push_back({{{"You ", SAND}, {"own", GREEN}, {" this world.", SAND}}}); else R1.push_back({{{"This world belongs to ", SAND}, {owner, WHITE}, {".", SAND}}}); if (pl.mod) R1.push_back({{{"You are a ", SAND}, {"Moderator", 0x7cf0ff}, {" and can break in every world.", SAND}}});
  if (meInfo.played >= 0) { char b[24]; snprintf(b, 24, "%.2f", (meInfo.played/1000+gone)/3600); const int d = int(meInfo.age/864e5); R1.push_back({{{"Total time played is ", SAND}, {b, WHITE}, {" hours. This account was created ", SAND}, {d ? std::to_string(d)+(d == 1 ? " day" : " days") : "today", WHITE}, {d ? " ago." : ".", SAND}}, 0, true}); }
  // words of different colours, wrapped together
  struct Word { string s; unsigned c; int x, y; }; std::vector<Word> L; std::vector<std::pair<int, int>> icons; int y = 0; for (auto& q : R1) { if (q.gap && y) y += 7*f; const int x0 = q.icon ? 18*P : 0, line = q.icon ? std::max(lh, 16*P) : lh; int x = x0; if (q.icon) icons.push_back({q.icon, y}); const int dy = (line-lh)/2; for (auto& b : q.b) for (size_t i = 0; i < b.s.size();) { size_t e = b.s.find(' ', i); e = e == string::npos ? b.s.size() : e+1; const string t = b.s.substr(i, e-i); i = e; const int tw = Gfx::width(t, f); if (x > x0 && x+tw-4*f > iw) { x = x0; y += lh; } if (x == x0 && t == " ") continue; L.push_back({t, b.c, x, y+dy}); x += tw; } y += line; }
  const int head = 38*P, foot = (pl.mod ? 23*P : 0)+28*P, body = std::min(y, VH-10*P-head-foot), h = head+body+foot, far = y-body; if (mouse.wheel || std::fabs(mouse.wheelF) > 1e-4) { const double step = std::fabs(mouse.wheelF) > 1e-4 ? mouse.wheelF : double(mouse.wheel); dlg.y -= int(std::lround(step*20*P)); mouse.wheel = 0; mouse.wheelF = 0; } dlg.y = std::clamp(dlg.y, 0, far); R r{(VW-w)/2, (VH-h)/2, w, h}; hot.push_back({0,0,VW,VH}); hot.push_back(r); G.panel("panel", r); const int x = r.x+10*P; int top = r.y+9*P; std::function<void()> run;
  { const R& g = G.get(pl.mod ? "flag_mod" : "flag_"+pl.flag); const int k = std::max(1, P*3/4); G.draw(g, x, top, g.w*k, g.h*k); G.text(pl.name, x+g.w*k+5*P, top+P, Gfx::width(pl.name, P*3/2) < iw-40*P ? P*3/2 : P, pl.mod ? 0x7cf0ff : WHITE); top += 15*P; }
  if (level) { const string s = "Level "+std::to_string(level); G.text(s, x, top+P, f, SAND); const int bx = x+Gfx::width(s, f)+4*P, bw = std::min(80*P, iw/3); G.fill(bx, top, bw, 8*P, 0x0c2430); G.fill(bx+P, top+P, bw-2*P, 6*P, 0x103c50); G.fill(bx+P, top+P, int((bw-2*P)*std::min(1., double(xp)/xpGoal)), 6*P, WHITE); G.text("("+money(xp)+"/"+money(xpGoal)+")", bx+bw+4*P, top+P, f, WHITE); }
  const R area{x, r.y+head, iw+P, body}; SDL_RenderSetClipRect(G.r, &area); for (auto& [k, iy] : icons) { if (k == QWRENCH) G.draw(G.get("flag_mod"), x, area.y+iy-dlg.y+2*P, 17*P*3/4, 9*P); else icon(k, x, area.y+iy-dlg.y, 15*P); } for (auto& q : L) G.text(q.s, x+q.x, area.y+q.y-dlg.y+2*f, f, q.c); SDL_RenderSetClipRect(G.r, nullptr);
  int by = r.y+head+body+4*P; if (pl.mod) { const int bw = (iw-3*P)/2; if (textButton({x, by, bw, 19*P}, pl.hidden ? "Become Visible" : "Become Invisible", pl.hidden ? "green" : "blue", 0x143848, f)) run = invis; if (textButton({x+bw+3*P, by, bw, 19*P}, noclip ? "Noclip: On" : "Noclip: Off", noclip ? "green" : "blue", 0x143848, f)) run = [] { setNoclip(!noclip); }; by += 23*P; }
  if (textButton({x, by, 66*P, 19*P}, "Continue", "blue", 0x143848, f)) run = shut; if (textButton({r.x+w-14*P, r.y-4*P, 18*P, 18*P}, "X", "steel", 0x0c2430, P)) run = shut; if (run) run(); }
static void drawDialog() {
  if (dlg.me) return drawProfile();
  struct Who { string name, note; int n, id; }; std::vector<Who> A; if (dlg.lock && mine) { for (auto& q : friendsL) A.push_back({q["name"].s, q["id"].i() ? "On the lock, here now" : "On the lock", q["n"].i(), 0}); for (auto& [id, o] : others) if (std::none_of(friendsL.begin(), friendsL.end(), [id = id](const J& q) { return q["id"].i() == id; })) A.push_back({o.name, "In this world", 0, id}); }
  const int P = G.P, f = G.small(), w = std::min((dlg.main ? 120 : 200)*P, VW-10*P), iw = w-18*P, n = int(dlg.b.size()), cols = !dlg.main && n > 4 ? 2 : 1, bh = 19*P, pitch = bh+3*P, br = (n+cols-1)/cols; auto L = Gfx::wrap(dlg.text, iw, f), none = Gfx::wrap("Nobody else is here. The person you want to add must be in this world.", iw, f); const int list = dlg.lock && mine ? A.empty() ? int(none.size())*12*f+4*P : int(A.size())*24*P+2*P : 0;
  const int tf = !dlg.main && Gfx::width(dlg.title, std::max(1, P*3/2)) < iw-24*P ? std::max(1, P*3/2) : P, h = 34*P+int(L.size())*12*f+(L.empty() ? 0 : 5*P)+list+(dlg.mixes ? int(std::size(RECIPES))*14*P+4*P : 0)+br*pitch+4*P; if ((mouse.wheel || std::fabs(mouse.wheelF) > 1e-4) && h > VH-6*P) { const double step = std::fabs(mouse.wheelF) > 1e-4 ? mouse.wheelF : double(mouse.wheel); dlg.y = std::clamp(dlg.y-int(std::lround(step*20*P)), 0, h-VH+6*P); mouse.wheel = 0; mouse.wheelF = 0; }
  R r{(VW-w)/2, std::max(3*P, (VH-h)/3)-dlg.y, w, h}; if (titleOpen || loginUi.open) { hot.push_back({0,0,VW,VH}); G.fill(0, 0, VW, VH, 0x062634, 120); } hot.push_back(r); G.panel("panel", r); const int x = r.x+9*P; int y = r.y+9*P; if (dlg.icon) icon(dlg.icon, x, y-P, 18*P); if (dlg.main) G.center(dlg.title, VW/2, y+5*P, P); else G.text(dlg.title, x+(dlg.icon ? 24*P : 0), y+8*P-7*tf/2, tf, 0xf4f8ff); y += 23*P;
  for (auto& l : L) { G.text(l, x, y, f, 0xf8e8b0); y += 12*f; } if (!L.empty()) y += 5*P; std::function<void()> run;
  if (list) { if (A.empty()) { for (auto& l : none) { G.text(l, x, y, f, 0x9cdcf4); y += 12*f; } y += 4*P; } for (auto& q : A) { G.panel("field", {x, y, iw, 22*P}); G.text(q.name, x+6*P, y+4*P, f); G.text(q.note, x+6*P, y+13*P, f, q.n ? 0x90ff78 : 0x9cdcf4); if (textButton({x+iw-49*P, y+2*P, 46*P, 18*P}, q.n ? "Remove" : "Add", q.n ? "red" : "green", q.n ? 0x3c0408 : 0x0c3010, f) && serverKnows()) run = [q] { send(q.n ? J::obj({{"t","access"}, {"n",q.n}}) : J::obj({{"t","access"}, {"id",q.id}})); }; y += 24*P; } if (!A.empty()) y += 2*P; }
  if (dlg.mixes) { for (auto& q : recipes()) { int X = x; for (int k = 0; k < 3; k++) { icon(SEED+q[k], X, y, 12*P); X += 14*P; string s = string(item(q[k])->name)+(k == 0 ? " +" : k == 1 ? " =" : ""); int g = f > 1 && iw < 200*P ? std::max(1, f-1) : f; G.text(s, X, y+6*P-7*g/2, g, 0xffffff, -1); X += Gfx::width(s, g)+3*P; } y += 14*P; } y += 4*P; }
  // left-aligned and as wide as their words
  int bw = 60*P; for (auto& b : dlg.b) bw = std::max(bw, Gfx::width(b.s, f)+16*P); if (dlg.main || cols > 1) bw = (iw-(cols-1)*3*P)/cols; for (int i = 0; i < n; i++) { R b{x+i%cols*(bw+3*P), y+i/cols*pitch, bw, bh}; if (textButton(b, dlg.b[i].s, dlg.b[i].buy ? "green" : "blue", dlg.b[i].buy ? 0x0c3010 : 0x143848, f)) run = dlg.b[i].f; }
  if (run) run(); }
static void drawUi(double dt) {
  hot.clear(); if (titleOpen || loginUi.open || worldsOpen || store) { pads.clear(); for (auto& l : logs) l.age += dt; } else { if (deal.s || form.open || amt.item) hot.push_back({0,0,VW,VH}); drawHud(dt); }
  if (titleOpen) drawTitle(); else if (loginUi.open) drawLogin(); else if (worldsOpen) drawWorlds();
  if (store) drawStore(dt); if (deal.s) drawDeal(dt); if (form.open) drawForm(); if (acnt.open) drawAcct(); if (amt.item) drawAmt(); if (dlg.open) drawDialog(); const int P = G.P, f = G.small();
  if (const int u = upd.st; u != update::Updater::Idle) { const bool on = u == update::Updater::Ready; const string s = on ? "New version ready, restarting" : "Downloading update "+std::to_string(int(100*std::min(1., upd.got/upd.all)))+"%"; const int w = std::max(110*P, Gfx::width(s, f)+16*P); R r{(VW-w)/2, 3*P, w, 20*P}; G.panel("panel", r); G.center(s, VW/2, r.y+6*P, f, 0xffe45c); G.fill(r.x+6*P, r.y+14*P, w-12*P, 2*P, 0x103c50); G.fill(r.x+6*P, r.y+14*P, int((w-12*P)*(on ? 1 : std::min(1., upd.got/upd.all))), 2*P, 0x5cc040);
    // not in the middle of a trade or while something is being typed or decided
    if (on) { if (readyAt == 0) readyAt = secs(); const bool busy = deal.s || amt.item || form.open || (secs()-readyAt < 60 && (chatOpen || dlg.open || acnt.open)); if (secs()-readyAt > 2.5 && !busy) restart = quitting = true; } }
  if (bannerT > 0) { bannerT -= dt; if (!dlg.open) G.center(bannerS, VW/2, VH/4, 3*P, 0xffffff, 0x181226, int(255*std::clamp(std::min(bannerT*2, (2.4-bannerT)*3), 0., 1.))); }
  if (toastT > 0) { toastT -= dt; int w = std::min(Gfx::width(toastS, f)+16*P, VW-8*P); R r{(VW-w)/2, store || titleOpen || loginUi.open || worldsOpen || (dlg.open && dlg.me) ? VH-24*P : deal.s ? 76*P : dlg.open || chatOpen ? VH-(VW < 4*21*P+174*P ? 104 : 70)*P : std::max(48*P, hudChatBottom+6*P), w, 18*P}; G.panel("panel", r); G.center(toastS, VW/2, r.y+9*P-7*f/2, f); }
}

// ---------- input ----------
static void submit() {
  if (worldsOpen) return enter(typed); string s = World::clean(typed, 90); openChat(false);
  if (s == "/el" || s == "/wave") act("wave"); else if (s == "/ol") act("death"); else if (s == "/ah") act("hurt"); else if (s == "/mix" || s == "/karisim") mixMenu(); else if (s == "/kemik") bones = !bones; else if (s == "/who" || s == "/kim") peopleMenu();
  else if (s == "/sound" || s == "/ses") { snd.mute = !snd.mute; conf.set("mute", snd.mute); saveConf(); logLine(snd.mute ? "Sound off." : "Sound on."); }
  else if (s == "/flag" || s == "/bayrak") { pl.flag = pl.flag == "tr" ? "az" : "tr"; conf.set("flag", pl.flag); saveConf(); send(J::obj({{"t","flag"}, {"flag",pl.flag}})); }
  else if (pl.mod && s == "/invis") invis(); else if (pl.mod && s == "/noclip") setNoclip(!noclip);
  else if (pl.mod && (s.rfind("/kick ", 0) == 0 || s.rfind("/mute ", 0) == 0 || s.rfind("/unmute ", 0) == 0)) { const size_t c = s.find(' '); string a = s.substr(1, c-1), n = s.substr(c+1); int k = 10; if (const size_t q = n.rfind(' '); a == "mute" && q != string::npos && q+1 < n.size() && n.size()-q < 6 && n.find_first_not_of("0123456789", q+1) == string::npos) { k = atoi(n.c_str()+q); n.resize(q); } send(J::obj({{"t","mod"}, {"a",a}, {"name",n}, {"min",k}})); }
  else if (s == "/yardim" || s == "/help") logLine("/mix seed recipes, /who players here, /sound toggle sound, /flag change flag, /wave wave. Use the wrench on a player to trade, on yourself to see your level, or on a lock to change its settings."); else if (!s.empty() && s[0] == '/') logLine("Unknown command. Type /help."); else if (!s.empty()) send(J::obj({{"t","chat"}, {"s",s}})); }
static void addText(const string& s) { size_t max = worldsOpen ? 16 : 90, n = 0; for (size_t i = 0; i < typed.size(); n++) ::next(typed, i); for (size_t i = 0; i < s.size() && n < max; n++) { unsigned c = ::next(s, i); if (c >= 32 && c != 127 && c != 0xFFFD) { if (worldsOpen && c >= 'a' && c <= 'z') c -= 32; utf8(typed, c); } } }
static void onEvent(const SDL_Event& e) {
  static double sx = 1, sy = 1; { int w, h; SDL_GetWindowSize(win, &w, &h); if (w && h) { sx = double(VW)/w; sy = double(VH)/h; } } static float wheelAcc = 0;
  switch (e.type) {
    case SDL_QUIT: quitting = true; break;
    case SDL_APP_WILLENTERBACKGROUND: keys.clear(); fingers.clear(); fingerWorld = false; mouse.down = mouse.world = false; saveLocal(); break;
    case SDL_APP_TERMINATING: quitting = true; saveLocal(); break;
    case SDL_FINGERDOWN: {
      const SDL_Point pt{int(e.tfinger.x*VW), int(e.tfinger.y*VH)};
      auto it = std::find_if(fingers.begin(), fingers.end(), [&](auto& q) { return q.first == e.tfinger.fingerId; });
      if (it == fingers.end()) fingers.push_back({e.tfinger.fingerId, pt}); else it->second = pt;
      bool hitUi = false; for (size_t i = hotPrev.size(); i--;) if (in(hotPrev[i], pt.x, pt.y)) { hitUi = true; break; }
      if (!hitUi && mouse.down && !mouse.world && ready && !worldsOpen && !store && !dlg.open && !deal.s && !form.open && !acnt.open && !amt.item) {
        fingerWorld = true; fingerWorldId = e.tfinger.fingerId; fingerWorldPos = pt;
      }
      break;
    }
    case SDL_FINGERMOTION: {
      const SDL_Point pt{int(e.tfinger.x*VW), int(e.tfinger.y*VH)};
      for (auto& q : fingers) if (q.first == e.tfinger.fingerId) q.second = pt;
      if (fingerWorld && e.tfinger.fingerId == fingerWorldId) fingerWorldPos = pt;
      break;
    }
    case SDL_FINGERUP: {
      std::erase_if(fingers, [&](const auto& q) { return q.first == e.tfinger.fingerId; });
      if (fingerWorld && e.tfinger.fingerId == fingerWorldId) fingerWorld = false;
      break;
    }
    case SDL_WINDOWEVENT: if (e.window.event == SDL_WINDOWEVENT_SIZE_CHANGED) { resize(); centerCam = true; } if (e.window.event == SDL_WINDOWEVENT_FOCUS_LOST) { keys.clear(); fingers.clear(); fingerWorld = false; } if (e.window.event == SDL_WINDOWEVENT_LEAVE) mouse.inside = false; if (e.window.event == SDL_WINDOWEVENT_ENTER) mouse.inside = true; break;
    case SDL_MOUSEMOTION: mouse.x = int(e.motion.x*sx); mouse.y = int(e.motion.y*sy); mouse.inside = true; break;
    case SDL_MOUSEBUTTONDOWN: { if (e.button.button != SDL_BUTTON_LEFT) break; mouse.x = int(e.button.x*sx); mouse.y = int(e.button.y*sy); mouse.px = mouse.x; mouse.py = mouse.y; mouse.down = true; mouse.world = true; mouse.owner = {-1,-1,-1,-1}; for (size_t i = hotPrev.size(); i--;) if (in(hotPrev[i], mouse.x, mouse.y)) { mouse.owner = hotPrev[i]; mouse.world = false; break; } if (!ready) mouse.world = false;
      if (mouse.world && npcOn) { auto [x, y] = toWorld(mouse.x, mouse.y); if (std::fabs(x-npc.x) < 18 && y < npc.y+2 && y > npc.y-62) { mouse.world = false; if (std::hypot(npc.x-pl.x, npc.y-pl.y) < T*3.8) talkTo(); else toast("Come closer to the Ringmaster"); } }
      if (mouse.world && tool == WRENCH) { auto [x, y] = toWorld(mouse.x, mouse.y); auto hit = [x = x, y = y](const Entity& o) { return std::fabs(x-o.x) < 14 && y < o.y+2 && y > o.y-46; }; bool found = false; if (hit(pl)) { profile(); mouse.world = false; } else for (auto& o : others) if (hit(o.second)) { personMenu(o.first, o.second.name); found = true; break; } if (!found && !hit(pl) && itemLock(at(fdiv(x), fdiv(y)))) { lockMenu(at(fdiv(x), fdiv(y))); mouse.world = false; } if (const int i = fdiv(x), j = fdiv(y), k = at(i, j); !found && !hit(pl) && (k == ENTRANCE || k == MUSICBOX || k == FURNACE)) { send(spotJ("look", j*WW+i)); mouse.world = false; } } break; }
    case SDL_MOUSEBUTTONUP: if (e.button.button == SDL_BUTTON_LEFT) { mouse.x = int(e.button.x*sx); mouse.y = int(e.button.y*sy); mouse.down = mouse.world = false; mouse.up = true; } break;
    case SDL_MOUSEWHEEL: { const double dy = e.wheel.preciseY != 0.f ? e.wheel.preciseY : double(e.wheel.y); mouse.wheelF += dy; wheelAcc += float(dy); int n = int(wheelAcc); wheelAcc -= n; mouse.wheel += n; } break;
    case SDL_TEXTINPUT: if (acnt.open) { if (!dlg.open) acntText(e.text.text); } else if (loginUi.open) { if (!dlg.open) loginText(e.text.text); } else if (form.open) { for (size_t i = 0; string(e.text.text).size() > i;) { const string in = e.text.text; unsigned c = ::next(in, i); string& o = form.f[form.cur]; if (c >= 32 && c != 127 && c != 0xFFFD && o.size() < (form.cur == 2 ? 33u : form.cur ? 16u : 40u)) utf8(o, c); } } else if (chatOpen || worldsOpen) addText(e.text.text); break;
    case SDL_KEYUP: case SDL_KEYDOWN: { const bool d = e.type == SDL_KEYDOWN; const SDL_Keycode k = e.key.keysym.sym; const auto sc = e.key.keysym.scancode; const bool cmd = e.key.keysym.mod & (KMOD_GUI|KMOD_CTRL);
      if (d && k == SDLK_F11 && !e.key.repeat) { SDL_SetWindowFullscreen(win, SDL_GetWindowFlags(win)&SDL_WINDOW_FULLSCREEN_DESKTOP ? 0 : SDL_WINDOW_FULLSCREEN_DESKTOP); break; }
      if (acnt.open && !dlg.open) { if (d) { if (k == SDLK_v && cmd) { if (char* c = SDL_GetClipboardText()) { acntText(c); SDL_free(c); } } else acntKey(k, cmd); } break; }
      if (loginUi.open && !dlg.open) { if (d) { if (k == SDLK_v && cmd) { if (char* c = SDL_GetClipboardText()) { loginText(c); SDL_free(c); } } else loginKey(k, cmd); } break; }
      if (titleOpen && !dlg.open) { if (d && (k == SDLK_RETURN || k == SDLK_KP_ENTER) && !e.key.repeat) { if (steam.on && !local) { titleOpen = false; enteredGame = true; showLobby(); } else openLogin(); } break; }
      if (chatOpen || worldsOpen) { if (!d) break; if (k == SDLK_RETURN || k == SDLK_KP_ENTER) { if (!e.key.repeat) submit(); } else if (k == SDLK_ESCAPE) { if (dlg.open) shut(); else if (chatOpen) openChat(false); } else if (k == SDLK_BACKSPACE) { while (!typed.empty() && (typed.back()&0xC0) == 0x80) typed.pop_back(); if (!typed.empty()) typed.pop_back(); if (cmd) typed.clear(); } else if (k == SDLK_v && cmd) { if (char* c = SDL_GetClipboardText()) { addText(c); SDL_free(c); } } break; }
      if (form.open && !dlg.open) { if (!d) break; string& o = form.f[form.cur]; if (k == SDLK_ESCAPE) { form.open = false; typing(); } else if (k == SDLK_TAB) form.cur = (form.cur+1)%3; else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) saveForm(); else if (k == SDLK_BACKSPACE) { while (!o.empty() && (o.back()&0xC0) == 0x80) o.pop_back(); if (!o.empty()) o.pop_back(); if (cmd) o.clear(); } break; }
      if (amt.item && !dlg.open) { if (!d) break; if (k >= SDLK_0 && k <= SDLK_9) { amt.n = std::min(9999, (amt.typed ? amt.n*10 : 0)+int(k-SDLK_0)); amt.typed = true; } else if (k == SDLK_BACKSPACE) amt.n /= 10; else if (k == SDLK_ESCAPE) amt.item = 0; else if (k == SDLK_RETURN || k == SDLK_KP_ENTER) sendAmt(); break; }
      if (deal.s && !dlg.open) { if (d && k == SDLK_ESCAPE) deals("cancel"); break; }
      if (d && k == SDLK_ESCAPE) { if (dlg.open) shut(); else if (store) { if (shelf.empty()) store = false; else { shelf.clear(); picked.clear(); storeY = 0; } } else if (drawer) drawer = false; else if (ready) mainMenu(); break; } if (store) break;
      if (!(d && cmd)) { if (sc == SDL_SCANCODE_LEFT || sc == SDL_SCANCODE_A) keys.left = d; if (sc == SDL_SCANCODE_RIGHT || sc == SDL_SCANCODE_D) keys.right = d; if (sc == SDL_SCANCODE_UP || sc == SDL_SCANCODE_W || sc == SDL_SCANCODE_SPACE) keys.up = d; if (sc == SDL_SCANCODE_DOWN || sc == SDL_SCANCODE_S) keys.down = d; if (sc == SDL_SCANCODE_X) keys.fist = d; }
      if (!d || cmd || e.key.repeat || !ready) break; if (k == SDLK_RETURN || k == SDLK_t) { openChat(true); SDL_FlushEvent(SDL_TEXTINPUT); } if (k >= SDLK_1 && k <= SDLK_6) pickSlot(k-SDLK_1); if (k == SDLK_e) drawer = !drawer; if (k == SDLK_q && tool == ITEM) send(J::obj({{"t","toss"}, {"item",held}, {"n",1}})); if (k == SDLK_PLUS || k == SDLK_EQUALS || k == SDLK_KP_PLUS) setZoom(goal+1); if (k == SDLK_MINUS || k == SDLK_KP_MINUS) setZoom(goal-1); break; }
  }
}
static void frame(double dt) {
  netTick(); if (ready) step(dt); if (S != goal) { S += (goal-S)*std::min(1., dt*14); if (std::fabs(goal-S) < .03) S = goal; view(); }
  if (!ready && (titleOpen || loginUi.open)) { camX = secs()*16; camY = GY*T-H*.62; centerCam = false; } else {
    double e = centerCam ? 1 : std::min(1., dt*8); centerCam = false; camX += (pl.x-W/2.-camX)*e; camY += (pl.y-H*.6-camY)*e; camX = W > WW*T ? (WW*T-W)/2. : std::clamp(camX, 0., double(WW*T-W)); camY = std::min(double(WH*T-H), camY);
  }
  drawWorld(); if (ready) drawTalk(); drawUi(dt); if (mouse.wheel && !titleOpen && !loginUi.open && !worldsOpen && !store && !dlg.open && !form.open && !acnt.open && !amt.item) setZoom(goal+(mouse.wheel > 0 ? 1 : -1)); mouse.wheel = 0; mouse.wheelF = 0; hotPrev = hot; mouse.up = false; G.sweep(); }
#include "selfcheck.hpp"

int main(int argc, char** argv) {
  bool off = false; string shots; int sw = 1100, sh = 680; for (int i = 1; i < argc; i++) { string a = argv[i]; if (a == "--offline") off = true; else if (a == "--no-update") noUpdate = true; else if (a == "--version") { printf("%d\n", UNDERLANDS_BUILD); return 0; } else if (a == "--server" && i+1 < argc) { string u = argv[++i]; useTls = false; if (u.rfind("https://", 0) == 0) { u.erase(0, 8); useTls = true; port = "443"; } else if (u.rfind("wss://", 0) == 0) { u.erase(0, 6); useTls = true; port = "443"; } else if (u.rfind("http://", 0) == 0) { u.erase(0, 7); port = "80"; } else if (u.rfind("ws://", 0) == 0) { u.erase(0, 5); port = "80"; } else port = "8123"; size_t s = u.find('/'); if (s != string::npos) u.resize(s); size_t c = u.rfind(':'); if (c != string::npos) { port = u.substr(c+1); u.resize(c); } host = u; if (port == "443") useTls = true; } else if (a == "--selfcheck" && i+1 < argc) shots = argv[++i]; else if (a == "--size" && i+1 < argc) sscanf(argv[++i], "%dx%d", &sw, &sh); else { printf("underlands [--server url|host:port] [--offline] [--size GxY]\n"); return a == "--help" ? 0 : 2; } }
#if defined(__APPLE__) && TARGET_OS_IPHONE
  noUpdate = true;
#endif
#ifdef UNDERLANDS_STEAM
  noUpdate = true;   // Steam delivers the updates
  if (shots.empty()) off = false;   // Steam release is strictly online-only
#endif
  // a newer version fetched earlier takes over right away
  { char *pp = SDL_GetPrefPath("Underlands", "Underlands"), *bb = SDL_GetBasePath(); upd.setup(pp ? pp : "", bb ? bb : ""); noUpdate |= off || !shots.empty() || !pp || !bb; SDL_free(pp); SDL_free(bb); }
  auto startNew = [&] {
#if !defined(_WIN32) && !(defined(__APPLE__) && TARGET_OS_IPHONE)
    const int v = upd.installed(); if (!v || !upd.prepare(v)) return; const string exe = upd.dir(v)+"underlands"; argv[0] = const_cast<char*>(exe.c_str()); execv(exe.c_str(), argv);
#endif
  }; if (!noUpdate) startNew();
  if (const char* w = getenv("UNDERLANDS_WORLD")) { goWorld = w; back = true;
#ifdef _WIN32
    _putenv_s("UNDERLANDS_WORLD", "");
#else
    unsetenv("UNDERLANDS_WORLD");
#endif
  }
  SDL_SetHint(SDL_HINT_RENDER_SCALE_QUALITY, "nearest"); SDL_SetHint(SDL_HINT_MOUSE_FOCUS_CLICKTHROUGH, "1");
#if defined(__APPLE__) && TARGET_OS_IPHONE
  SDL_SetHint(SDL_HINT_ORIENTATIONS, "LandscapeLeft LandscapeRight");
#endif
  // Initialize Steam BEFORE creating the window/renderer so Steam Overlay (Shift+Tab) hooks Metal/OpenGL/D3D cleanly
  if (shots.empty() || getenv("STEAM_TEST")) { char* q = SDL_GetBasePath(); const string at = q ? q : ""; if (!steam.start(at)) steam.start(at+"../MacOS/"); SDL_free(q); }
#if defined(__APPLE__) && TARGET_OS_IPHONE
  underlands_ios_kbd_init();
#endif
  if (SDL_Init(SDL_INIT_VIDEO)) { fprintf(stderr, "Could not start SDL: %s\n", SDL_GetError()); return 1; } if (SDL_InitSubSystem(SDL_INIT_AUDIO)) fprintf(stderr, "No sound: %s\n", SDL_GetError());
#if defined(__APPLE__) && TARGET_OS_IPHONE
  win = SDL_CreateWindow("Bonk Worlds", SDL_WINDOWPOS_UNDEFINED, SDL_WINDOWPOS_UNDEFINED, 0, 0, SDL_WINDOW_FULLSCREEN|SDL_WINDOW_ALLOW_HIGHDPI);
#else
  win = SDL_CreateWindow("Bonk Worlds", SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED, sw, sh, SDL_WINDOW_RESIZABLE|SDL_WINDOW_ALLOW_HIGHDPI);
#endif
  if (win) G.r = SDL_CreateRenderer(win, -1, SDL_RENDERER_ACCELERATED|SDL_RENDERER_PRESENTVSYNC|SDL_RENDERER_TARGETTEXTURE); if (win && !G.r) G.r = SDL_CreateRenderer(win, -1, SDL_RENDERER_SOFTWARE); if (!G.r) { fprintf(stderr, "Could not open the window: %s\n", SDL_GetError()); return 1; }
  SDL_SetWindowMinimumSize(win, 380, 420); SDL_SetRenderDrawBlendMode(G.r, SDL_BLENDMODE_BLEND); char* bp = SDL_GetBasePath(); string dir = string(bp ? bp : "")+"assets/"; SDL_free(bp); if (!G.load(dir)) { fprintf(stderr, "Artwork not found: %s\n", dir.c_str()); return 1; }
  if (!loadSky(dir)) { fprintf(stderr, "Sky artwork not found: %s\n", dir.c_str()); return 1; }
  if (SDL_Surface* ic = SDL_LoadBMP((dir+"icon.bmp").c_str())) { SDL_SetWindowIcon(win, ic); SDL_FreeSurface(ic); }
  { std::vector<unsigned char> b(128*128*4); for (int y = 0; y < 128; y++) for (int x = 0; x < 128; x++) { double d = (std::hypot(x-63.5, y-63.5)-4)/60, a = d < 0 ? .15 : d < .5 ? .15-.2*d : d < 1 ? .1-.1*d : 0; unsigned char* p = &b[(y*128+x)*4]; p[0] = 255; p[1] = 165; p[2] = 60; p[3] = (unsigned char)(a*255); } glow = SDL_CreateTexture(G.r, SDL_PIXELFORMAT_RGBA32, SDL_TEXTUREACCESS_STATIC, 128, 128); SDL_UpdateTexture(glow, nullptr, b.data(), 512); SDL_SetTextureBlendMode(glow, SDL_BLENDMODE_ADD); }
  if (!shots.empty()) { testing = true; prefs = shots+"/"; testSave(shots); } else if (char* p = SDL_GetPrefPath("Underlands", "Underlands")) { prefs = p; SDL_free(p); }
  { string t; J c; if (readFile(prefs+"settings.json", t) && J::parse(t, c) && c.t == J::Obj) conf = c; } if (conf["flag"].s == "az") pl.flag = "az"; snd.mute = conf["mute"].yes(); if (steam.on) pl.name = steam.name; if (!goWorld.empty()) { titleOpen = false; enteredGame = true; } pl.x = spawnX*T+16; pl.y = (spawnY+1)*T; SDL_StopTextInput(); if (shots.empty()) snd.open(); resize(); centerCam = true;
  if (off) goOffline(); else ws.start(host, port, useTls); int code = 0;
  if (!shots.empty()) code = selfcheck(shots); else { bool fine = false; Uint64 last = SDL_GetPerformanceCounter(); while (!quitting) { SDL_Event e; while (SDL_PollEvent(&e)) onEvent(e); Uint64 n = SDL_GetPerformanceCounter(); double real = double(n-last)/SDL_GetPerformanceFrequency(); last = n; frame(std::min(.04, real)); if (!noUpdate && !fine && secs() > 4) { fine = true; upd.healthy(); } SDL_RenderPresent(G.r); if (real < .002) SDL_Delay(4); } }
  saveLocal(); ws.close(); snd.close(); steam.stop(); upd.finish(); if (!noUpdate) upd.healthy(); SDL_Quit();
#ifndef _WIN32
  if (restart) { setenv("UNDERLANDS_WORLD", goWorld.c_str(), 1); startNew(); fprintf(stderr, "Could not start the new version\n"); }
#endif
  return code;
}
