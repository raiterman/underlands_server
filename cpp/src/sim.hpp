// World rules. The server runs this for everyone; the game runs the same code when playing offline.
// Messages and the save file match the browser version, so both can share a server and a world.
#pragma once
#include "json.hpp"
#include <algorithm>
#include <functional>
#include <map>
#include <memory>
#include <random>
#include <set>

namespace sim {
constexpr int T = 32, WW = 100, WH = 40, GY = 18, SPAWN = 50, DOOR = 13, BEDROCK = 4, LAVA = 18, LOCK = 20, ATM = 21, XMAS_BLOCK = 22, EMERALD_BLK = 23, SAPPHIRE_BLK = 24, NEON_BLK = 25, ROYAL_BLK = 26, CANDY_BLK = 27, SUGARCANE = 28, CHANDELIER = 29, GLASS = 14, LAMP = 16, CAVE = 17, SEED = 100, GEAR = 200, MAX = 200, GEM = -1;
constexpr int PICKAXE = 201, CROWN = 202, WINGS = 203, XMAS_PICKAXE = 210, GOLD_ARMOR = 215, DIAMOND_SWORD = 218, NEVER = 1<<30, ATM_GEMS = 560;
constexpr double ATM_CD = 86400000.0;

// hp = punches, grow = seconds, gem = most gems one break can give, c = [main, dark, light]
struct Item { int id; const char* name; const char* img; int hp, grow, gem; unsigned c[3]; const char* info = ""; bool bg = false, lock = false; const char* wear = nullptr; int rare = 0; };
inline const Item ITEMS[] = {
  {1,"Toprak","dirt",3,15,6,{0xad6020,0x8c401c,0xc88830}}, {2,"Taş","stone",5,25,10,{0x747c87,0x5c646f,0xa4acb4}}, {3,"Ahşap","wood",4,60,18,{0xbd8240,0x5a3413,0xdba45c}},
  {4,"Ana kaya","bedrock",NEVER,0,0,{}}, {5,"Kum","sand",2,35,10,{0xe2be6c,0xb08440,0xf6dc94}}, {6,"Tuğla","brick",5,75,24,{0xb8463a,0x8a2c24,0xcdb8a4}},
  {7,"Kütük","log",4,45,14,{0x6f4524,0x472a14,0x8e5c32}}, {8,"Yaprak","leaves",2,50,12,{0x2c8a1c,0x0c4a12,0x7fdc34}}, {9,"Buz","ice",3,120,35,{0xa0dcf4,0x5aa4cc,0xeafcff}},
  {10,"Kar","snow",2,90,25,{0xeaf0fa,0xa0b4d0,0xffffff}}, {11,"Altın cevheri","gold",6,240,80,{0xf4c020,0xb0740c,0xfff08c}}, {12,"Yakut cevheri","ruby",7,420,160,{0xe02c4c,0x8c1030,0xff9cac}},
  {13,"Kapı","door",NEVER,0,0,{}}, {14,"Cam","glass",2,150,40,{0xa8dcec,0x5c9cb4,0xf0fcff}}, {15,"Mermer","marble",5,180,50,{0xe4e0dc,0xa49c9c,0xffffff}},
  {16,"Fener","lantern",3,300,110,{0xffc040,0x5a3413,0xfff4b0}}, {17,"Mağara Duvarı","cave",3,30,5,{0x4a2a1c,0x2c1810,0x6a4030},"Boşlukların arkasını kaplayan duvar.",true}, {18,"Lav","lava",4,100,30,{0xf06414,0xa01c08,0xffd040}},
  {20,"Dünya Kilidi","lock",6,0,0,{0xf4c020,0xb0740c,0xfff29c},"Bir dünyaya koyunca orası senin olur. Senden başkası blok kıramaz ve koyamaz.",false,true},
  {21,"ATM","atm",6,0,0,{0x2a66b0,0x163868,0x78c8ff},"24 saatte bir 560 gem verir. Hazır olduğunda vurarak topla."},
  {22,"Yılbaşı Elması","xmas_gem",4,0,0,{0xe02840,0x801020,0xffe880},"Kırınca %3 ihtimalle 50.000 gem verir! Blok geri düşmez."},
  {23,"Zümrüt Blok","emerald_blk",5,0,0,{0x1aa858,0x0a3820,0x56f098},"Zümrüt paketinden çıkan değerli dekor bloğu."},
  {24,"Safir Blok","sapphire_blk",5,0,0,{0x1c58c8,0x0a1c48,0x58a8ff},"Safir paketinden çıkan derin mavi blok."},
  {25,"Neon Blok","neon_blk",3,0,0,{0x20f8ff,0x181432,0xff28c8},"Karanlıkta parlayan neon blok."},
  {26,"Altın Çerçeve","royal_blk",4,0,0,{0xffd84a,0x5c1028,0xffe880},"Kraliyet paketinden çıkan altın süslemeli blok."},
  {27,"Şeker Blok","candy_blk",3,0,0,{0xe0283c,0x601018,0xfff8f8},"Tatlı çizgili şeker bloğu."},
  {28,"Sugarcane","sugarcane",3,25,65,{0x58c838,0x2c781c,0xa8f470},"Hızlı büyür, çok bol gem düşürür!"},
  {29,"Chandelier","chandelier",5,60,220,{0xffd84a,0x8a580c,0xfff8b0},"Efsane farm bloğu! Çok yüksek gem düşürür ve ışık saçar."},
  {201,"Altın Kazma",0,0,0,0,{},"Blokları iki kat hızlı kırar ve vurdukça yıldız saçar.",false,false,"hand",80}, {202,"Kral Tacı",0,0,0,0,{},"Başında parlayan altın taç.",false,false,"head",120},
  {203,"Melek Kanadı",0,0,0,0,{},"Havadayken bir kez daha zıplatır.",false,false,"back",200}, {204,"Kırmızı Şapka",0,0,0,0,{},"Siperlikli kırmızı şapka.",false,false,"head",15},
  {205,"Güneş Gözlüğü",0,0,0,0,{},"Kapkara camlı havalı gözlük.",false,false,"face",30}, {206,"Kırmızı Tişört",0,0,0,0,{},"Kısa kollu kırmızı tişört.",false,false,"shirt",12},
  {207,"Mavi Tişört",0,0,0,0,{},"Kısa kollu mavi tişört.",false,false,"shirt",12}, {208,"Kot Pantolon",0,0,0,0,{},"Sağlam mavi kot.",false,false,"pants",14}, {209,"Deri Bot",0,0,0,0,{},"Koyu kahverengi bot.",false,false,"feet",16},
  {210,"Yılbaşı Kazması",0,0,0,0,{},"Çok nadir yılbaşı kazması! Blokları 3 kat hızlı kırar ve yıldız saçar.",false,false,"hand",500},
  {211,"Korsan Şapkası",0,0,0,0,{},"Altın işlemeli siyah korsan şapkası.",false,false,"head",90},
  {212,"Siber Vizör",0,0,0,0,{},"Parlayan neon siber gözlük.",false,false,"face",180},
  {213,"Zümrüt Pelerin",0,0,0,0,{},"Zümrüt yeşili asil pelerin.",false,false,"back",350},
  {214,"Mor Kapüşonlu",0,0,0,0,{},"Rahat mor kapüşonlu.",false,false,"shirt",45},
  {215,"Altın Zırh",0,0,0,0,{},"Parlayan saf altın göğüs zırhı.",false,false,"shirt",260},
  {216,"Altın Pantolon",0,0,0,0,{},"Altın kaplamalı sağlam pantolon.",false,false,"pants",240},
  {217,"Alev Botu",0,0,0,0,{},"Ateş gibi parlayan botlar.",false,false,"feet",300},
  {218,"Elmas Kılıç",0,0,0,0,{},"Efsanevi elmas kılıç! Blokları 4 kat hızlı kırar ve yıldız saçar.",false,false,"hand",600},
};
inline const Item* item(int k) { static const auto tab = [] { std::vector<const Item*> v(GEAR+32); for (auto& i : ITEMS) v[i.id] = &i; return v; }(); return k > 0 && k < int(tab.size()) ? tab[k] : nullptr; }
inline const int RECIPES[][3] = {{1,2,5},{1,5,7},{1,7,8},{2,7,3},{2,5,6},{5,8,10},{2,10,9},{5,6,11},{9,11,12},{5,9,14},{2,9,15},{11,14,16},{5,18,14}};
struct Offer { const char *id, *cat; int price, item, count, seeds = 0, rareItem = 0; double rareChance = 0; };
inline const Offer SHOP[] = {
  {"pickaxe","one",100000,201,1},{"wings","one",50000,203,1},{"crown","one",25,202,1},{"diamond_sword","one",250000,218,1},
  {"lock","lock",100,20,1},
  {"seeds","pack",10,0,0,5},{"sugarcane_pack","pack",20,28,150},{"chandelier_pack","pack",50,29,100},{"atm","pack",1000,21,5},{"xmas","pack",100,22,50,0,210,0.03},
  {"emerald_pack","pack",250,23,30},{"sapphire_pack","pack",250,24,30},{"neon_pack","pack",150,25,40},{"royal_pack","pack",400,26,25,0,215,0.05},{"candy_pack","pack",75,27,40},
  {"cave","pack",8,17,20},{"glass","pack",15,14,20},{"marble","pack",20,15,20},{"lantern","pack",30,16,10},
  {"cap","wear",15,204,1},{"shades","wear",20,205,1},{"red","wear",12,206,1},{"blue","wear",12,207,1},{"jeans","wear",14,208,1},{"boots","wear",10,209,1},
  {"hoodie","wear",1200,214,1},{"pirate","wear",2500,211,1},{"visor","wear",6000,212,1},{"cape","wear",12000,213,1},{"gold_armor","wear",15000,215,1},{"gold_pants","wear",12000,216,1},{"flame_boots","wear",18000,217,1},
};
inline int mix(int a, int b) { for (auto& r : RECIPES) if ((r[0]==a && r[1]==b) || (r[0]==b && r[1]==a)) return r[2]; return 0; }
inline bool isSeed(int n) { return n > SEED && n < GEAR; }
inline bool isDecorBlock(int k) { return k >= XMAS_BLOCK && k <= CANDY_BLK; }
inline bool isItem(int n) { const Item* i = item(isSeed(n) ? n-SEED : n); return i && (n > GEAR ? i->wear != nullptr : n > SEED ? i->grow > 0 : i->grow > 0 || i->lock || i->id == ATM || isDecorBlock(i->id)); }
inline J catalogJ() {
  J its = J::arr(), sh = J::arr();
  for (auto& I : ITEMS) {
    J c = J::list({int(I.c[0]), int(I.c[1]), int(I.c[2])});
    bool glow = I.id == LAMP || I.id == LAVA || I.id == XMAS_BLOCK || I.id == NEON_BLK || I.id == CHANDELIER;
    int power = I.id == DIAMOND_SWORD ? 4 : I.id == XMAS_PICKAXE ? 3 : I.id == PICKAXE ? 2 : 1;
    J o = J::obj({{"id",I.id}, {"name",I.name}, {"img",I.img ? I.img : ""}, {"hp",I.hp}, {"grow",I.grow}, {"gem",I.gem},
      {"c",c}, {"info",I.info ? I.info : ""}, {"bg",I.bg}, {"lock",I.lock}, {"wear",I.wear ? I.wear : ""},
      {"rare",I.rare}, {"decor",isDecorBlock(I.id)}, {"glow",glow}, {"power",power}});
    its.push(o);
  }
  for (auto& O : SHOP) {
    const Item* I = O.item ? item(O.item) : nullptr;
    const char* title = O.item == ATM ? "ATM Paketi" : O.item == XMAS_BLOCK ? "Yılbaşı Paketi" : O.item == SUGARCANE ? "Sugarcane Paketi" : O.item == CHANDELIER ? "Chandelier Paketi" : O.item == EMERALD_BLK ? "Zümrüt Paketi" : O.item == SAPPHIRE_BLK ? "Safir Paketi" : O.item == NEON_BLK ? "Neon Paketi" : O.item == ROYAL_BLK ? "Kraliyet Paketi" : O.item == CANDY_BLK ? "Şeker Paketi" : I ? I->name : "Tohum Paketi";
    const char* info = O.seeds ? "İçinden rastgele 5 tohum çıkar: toprak, taş, kum, kütük veya yaprak." : O.item == XMAS_BLOCK ? "50 Yılbaşı Elması çıkar (%3 Yılbaşı Kazması). Blok kırınca %3 ihtimalle 50.000 gem!" : O.item == ROYAL_BLK ? "25 adet Altın Çerçeve çıkar. %5 ihtimalle Altın Zırh düşer!" : (I && I->info && *I->info) ? I->info : "Yerleştirmeye hazır blok.";
    bool gold = O.item == PICKAXE || O.item == XMAS_BLOCK || O.item == DIAMOND_SWORD || O.item == ROYAL_BLK || O.item == CHANDELIER;
    sh.push(J::obj({{"id",O.id}, {"cat",O.cat}, {"price",O.price}, {"item",O.item}, {"count",O.count}, {"seeds",O.seeds},
      {"rareItem",O.rareItem}, {"rareChance",O.rareChance}, {"title",title}, {"info",info}, {"gold",gold}}));
  }
  return J::obj({{"t","catalog"}, {"items",its}, {"shop",sh}});
}
inline bool solid(int k) { return k > 0 && k != DOOR; }
inline int fdiv(double v) { return int(std::floor(v/T)); }

using Map = std::vector<unsigned char>;
struct Tree { int k; double end; int n; bool mixed; };
struct Drop { int id, item, n; double x, y, from, born; };
struct Profile { std::map<int,int> inv; int gems = 0; double seen = 0; std::map<std::string,int> worn; };
using Profiles = std::map<std::string, std::shared_ptr<Profile>>;
struct Player { int id; std::string token, name, flag; std::shared_ptr<Profile> prof; double x, y, cool = 0, talk = 0, told = 0; J s = J(); bool moved = false; };
struct Env { std::function<void(int, const J&)> send; std::function<double()> now, rand; };

inline bool goodToken(const std::string& t) { if (t.size() < 16 || t.size() > 64) return false; for (char c : t) if (!isalnum((unsigned char)c) && c != '-') return false; return true; }
inline std::string newToken() { static std::random_device rd; std::string s; char b[9]; for (int i = 0; i < 4; i++) { snprintf(b, 9, "%08x", unsigned(rd())); s += b; } return s; }
inline J bagJ(const std::map<int,int>& m) { J o = J::obj(); for (auto& [k, n] : m) o.set(std::to_string(k), n); return o; }
inline J wornJ(const std::map<std::string,int>& m) { J o = J::obj(); for (auto& [k, n] : m) o.set(k, n); return o; }

class World {
 public:
  std::string name; Env& env; Profiles& profiles; Map map, bg; bool dirty = false, touched = false;
  std::string ownerToken, ownerName; std::map<int, Player> players; std::map<int, Tree> trees; std::map<int, double> atms; std::map<int, Drop> drops; int nextDrop = 1;
  struct Hurt { int n; double at; }; std::map<int, Hurt> dmg;

  World(Env& e, Profiles& p, std::string n, const J& save = J()) : name(std::move(n)), env(e), profiles(p) {
    if (!unpack(save["map"], map)) { generate(); return; }
    touched = true; if (!unpack(save["bg"], bg)) { bg.assign(WW*WH, 0); std::fill(bg.begin()+GY*WW, bg.end(), CAVE); }
    ownerToken = save["owner"]["token"].s; ownerName = save["owner"]["name"].s;
    for (auto& t : save["trees"].a) if (t.a.size() == 2) { int k = t.a[1]["k"].i(), key = t.a[0].i(-1); if (key >= 0 && key < WW*WH && item(k) && item(k)->grow) trees[key] = {k, t.a[1]["end"].num(), t.a[1]["n"].i(2), t.a[1]["mixed"].yes()}; }
    for (auto& a : save["atms"].a) if (a.a.size() == 2) { int key = a.a[0].i(-1); if (key >= 0 && key < WW*WH && map[key] == ATM) atms[key] = a.a[1].num(); }
    for (int key = 0; key < WW*WH; key++) if (map[key] == ATM && !atms.count(key)) atms[key] = env.now()+ATM_CD;
    for (auto& d : save["drops"].a) { int it = d["item"].t == J::Str ? GEM : d["item"].i(); if (it != GEM && !isItem(it)) continue; Drop q{d["id"].i(), it, d["n"].i(1), d["x"].num(), d["y"].num(), d["from"].num(), d["born"].num()}; drops[q.id] = q; nextDrop = std::max(nextDrop, q.id+1); }
  }
  J save() const {
    J o = J::obj({{"map", pack(map)}, {"bg", pack(bg)}, {"owner", ownerToken.empty() ? J() : J::obj({{"token", ownerToken}, {"name", ownerName}})}}), t = J::arr(), a = J::arr(), d = J::arr();
    for (auto& [k, v] : trees) t.push(J::list({k, J::obj({{"k", v.k}, {"end", v.end}, {"n", v.n}, {"mixed", v.mixed}})}));
    for (auto& [k, v] : atms) a.push(J::list({k, v}));
    for (auto& [k, v] : drops) d.push(dropJ(v));
    o.set("trees", t); o.set("atms", a); o.set("drops", d); return o;
  }
  void generate() {
    bg.assign(WW*WH, 0); std::fill(bg.begin()+GY*WW, bg.end(), CAVE); map.assign(WW*WH, 0);
    for (int y = GY; y < WH; y++) for (int x = 0; x < WW; x++) { double deep = double(y-GY)/(WH-GY), q = env.rand();
      map[y*WW+x] = y >= WH-2 ? BEDROCK : deep > .5 && q < .012 ? 12 : deep > .3 && q < .035 ? 11 : deep > .5 && q < .075 ? LAVA : y > GY+1 && q < .1+deep*.3 ? 2 : 1; }
    map[(GY-1)*WW+SPAWN] = DOOR; map[GY*WW+SPAWN] = BEDROCK;
  }
  int at(int i, int j) const { return i<0||i>=WW||j>=WH ? BEDROCK : j<0 ? 0 : map[j*WW+i]; }

  void join(int id, const std::string& token, const std::string& flag, const std::string& nm) {
    if (players.count(id)) return;
    auto& prof = profiles[token]; if (!prof) prof = std::make_shared<Profile>(); prof->seen = env.now();
    Player p{id, token, nm, flag == "az" ? "az" : "tr", prof, SPAWN*T+16.0, GY*T*1.0}; p.s = J::list({p.x, p.y, 0, 0, 0, 1, "", 0, 0});
    cast(J::obj({{"t","join"}, {"p", pub(p)}}));
    J m = J::obj({{"t","welcome"}, {"id",id}, {"token",token}, {"name",nm}, {"world",name}, {"mine", !ownerToken.empty() && ownerToken == token}}), tr = J::arr(), am = J::arr(), dr = J::arr(), pl = J::arr(), a = J::arr(), b = J::arr();
    if (!ownerToken.empty()) m.set("owner", ownerName);
    for (int k : map) a.push(k); for (int k : bg) b.push(k); for (auto& t : trees) tr.push(treeMsg(t.first)); for (auto& q : atms) am.push(atmMsg(q.first)); for (auto& d : drops) dr.push(dropJ(d.second)); for (auto& q : players) pl.push(pub(q.second));
    m.set("map", a); m.set("bg", b); m.set("trees", tr); m.set("atms", am); m.set("drops", dr); m.set("players", pl); m.set("inv", bagJ(prof->inv)); m.set("gems", prof->gems); m.set("wear", wornJ(prof->worn));
    players.emplace(id, std::move(p)); env.send(id, m); dirty = true;
  }
  void leave(int id) { auto it = players.find(id); if (it == players.end()) return; auto& p = it->second; if (!p.prof->gems && p.prof->inv.empty()) profiles.erase(p.token); players.erase(it); cast(J::obj({{"t","leave"}, {"id",id}})); }

  void handle(int id, const J& m) {
    auto it = players.find(id); if (it == players.end()) return; Player& p = it->second; const std::string& t = m["t"].s; auto& inv = p.prof->inv; const double now = env.now();
    if (t == "p" && m["s"].a.size() == 9) {
      const auto& s = m["s"].a; for (int k : {0,1,2,3,7,8}) if (s[k].t != J::Num) return;
      double x = s[0].n, y = s[1].n; if (x < 0 || x > WW*T || y < -4000 || y > WH*T) return;
      const std::string& a = s[6].s; bool ok = a == "punch" || a == "wave" || a == "hurt" || a == "death";
      p.x = x; p.y = y; p.s = J::list({x, y, s[2].n, s[3].n, int(s[4].yes()), int(s[5].yes()), ok ? a : "", std::clamp(s[7].n, -90., 90.), s[8].n}); p.moved = true;
    } else if (t == "flag") { if (m["flag"].s == "az" || m["flag"].s == "tr") { p.flag = m["flag"].s; cast(J::obj({{"t","flag"}, {"id",id}, {"flag",p.flag}})); } }
    else if (t == "chat") {
      if (m["s"].t != J::Str || now < p.talk) return; std::string s = clean(m["s"].s, 90); if (s.empty()) return;
      p.talk = now+700; cast(J::obj({{"t","chat"}, {"id",id}, {"name",p.name}, {"s",s}}));
    } else if (t == "buy") {
      const Offer* o = nullptr; for (auto& q : SHOP) if (m["id"].s == q.id) o = &q; if (!o) return;
      const char* gear = o->item ? item(o->item)->wear : nullptr;
      if (gear && inv.count(o->item)) return say(p, "Bu eşya zaten sende var");
      if (o->item && count(p, o->item)+o->count > MAX) return say(p, "Envanterinde yer yok");
      if (p.prof->gems < o->price) return say(p, std::to_string(o->price-p.prof->gems)+" gem daha lazım");
      p.prof->gems -= o->price; std::map<int,int> got; auto give = [&](int k, int n) { inv[k] = std::min(MAX, count(p, k)+n); got[k] += n; };
      if (o->item) give(o->item, o->count); else for (int n = 0; n < o->seeds; n++) { static const int L[] = {1,2,5,7,8}; give(SEED+L[pick(5)], 1); }
      if (gear) { p.prof->worn[gear] = o->item; wear(p); }
      if (o->rareItem && !inv.count(o->rareItem) && env.rand() < o->rareChance) {
        give(o->rareItem, 1);
        if (const char* rw = item(o->rareItem)->wear) { p.prof->worn[rw] = o->rareItem; wear(p); }
        say(p, std::string("ÇOK NADİR! ")+item(o->rareItem)->name+" kazandın!");
      }
      bag(p); env.send(id, J::obj({{"t","bought"}, {"got",bagJ(got)}}));
    } else if (t == "wear") {
      int k = m["item"].i(); if (!isItem(k) || !item(k) || !item(k)->wear || !inv.count(k)) return; auto& w = p.prof->worn; const char* slot = item(k)->wear;
      if (w.count(slot) && w[slot] == k) w.erase(slot); else w[slot] = k; wear(p);
    } else if (t == "trash" || t == "toss") {
      if (!m["item"].isInt() || !m["n"].isInt()) return; int k = m["item"].i(), n = m["n"].i(); if (!isItem(k) || n < 1 || count(p, k) < n) return;
      if (t == "toss") { bool right = p.s.a[4].yes(); int i = fdiv(p.x)+(right ? 1 : -1), j = fdiv(p.y-15); if (j < 0 || i < 0 || i >= WW || solid(at(i, j))) return say(p, "Önünde yer yok"); drop(i, j, k, n, i*T+16+(right ? 6 : -6)); }
      take(p, k, n); bag(p);
    } else if (t == "hit" || t == "use") {
      if (!m["i"].isInt() || !m["j"].isInt()) return; int i = m["i"].i(), j = m["j"].i(); if (i<0 || i>=WW || j<0 || j>=WH || now < p.cool) return;
      if (std::hypot(i*T+16-p.x, j*T+16-(p.y-15)) > T*3.4) return;
      p.cool = now+150;
      if (!ownerToken.empty() && ownerToken != p.token) { if (now > p.told) { p.told = now+1500; say(p, "Bu dünya kilitli. Sahibi: "+ownerName); } return; }
      if (t == "hit") hit(p, i, j); else use(p, i, j, m["item"].isInt() ? m["item"].i() : 0);
    }
  }
  // call about 15 times a second
  void tick() {
    const double now = env.now(); J l = J::arr(); for (auto& [id, p] : players) if (p.moved) { l.push(J::list({id, p.s})); p.moved = false; }
    if (!l.a.empty() && players.size() > 1) cast(J::obj({{"t","ps"}, {"l",l}}));
    for (auto& [id, p] : players) { bool got = false;
      for (auto it = drops.begin(); it != drops.end();) { Drop& d = it->second;
        if (now-d.born < 350 || std::fabs(d.x-p.x) > 20 || std::fabs(d.y-(p.y-12)) > 24) { ++it; continue; }
        if (d.item == GEM) p.prof->gems += d.n; else { if (count(p, d.item)+d.n > MAX) { ++it; continue; } p.prof->inv[d.item] += d.n; }
        cast(J::obj({{"t","take"}, {"d",d.id}, {"by",id}})); it = drops.erase(it); got = true; }
      if (got) bag(p); }
  }
  // control characters out, runs of blanks to one space, at most n letters
  static std::string clean(const std::string& s, int n) { std::string r; bool gap = false; for (size_t i = 0; i < s.size() && n > 0;) { unsigned c = ::next(s, i); if (c <= 32 || (c >= 127 && c <= 160) || c == 0xAD || c == 0x1680 || (c >= 0x2000 && c <= 0x200F) || (c >= 0x2028 && c <= 0x202F) || (c >= 0x205F && c <= 0x206F) || c == 0x3000 || c == 0xFEFF || (c >= 0xE000 && c <= 0xF8FF) || c == 0xFFFD) { gap = !r.empty(); continue; } if (gap) { r += ' '; gap = false; if (!--n) break; } utf8(r, c); n--; } return r; }

 private:
  static bool unpack(const J& v, Map& out) { if (v.t == J::Str && v.s.size() == WW*WH) { out.clear(); for (char c : v.s) out.push_back(c >= 'a' ? c-'a'+10 : c-'0'); } else if (v.t == J::Arr && v.a.size() == WW*WH) { out.clear(); for (auto& c : v.a) out.push_back(c.i()); } else return false; for (auto& k : out) if (k && (k > SEED || !item(k))) k = 0; return true; }
  static std::string pack(const Map& m) { std::string s; for (int k : m) s += char(k < 10 ? '0'+k : 'a'+k-10); return s; }
  static J dropJ(const Drop& d) { return J::obj({{"id",d.id}, {"x",d.x}, {"y",d.y}, {"item", d.item == GEM ? J("gem") : J(d.item)}, {"n",d.n}, {"from",d.from}, {"born",d.born}}); }
  static int count(const Player& p, int k) { auto it = p.prof->inv.find(k); return it == p.prof->inv.end() ? 0 : it->second; }
  static void take(Player& p, int k, int n) { if ((p.prof->inv[k] -= n) <= 0) p.prof->inv.erase(k); }
  int pick(int n) { return std::min(n-1, int(env.rand()*n)); }
  void cast(const J& m) { for (auto& p : players) env.send(p.first, m); }
  void say(const Player& p, const std::string& s) { env.send(p.id, J::obj({{"t","msg"}, {"s",s}})); }
  J treeMsg(int key) { auto it = trees.find(key); if (it == trees.end()) return J::obj({{"t","tree"}, {"key",key}, {"k",0}}); auto& t = it->second; return J::obj({{"t","tree"}, {"key",key}, {"k",t.k}, {"n",t.n}, {"mixed",t.mixed}, {"rem",std::max(0., t.end-env.now())}, {"total",item(t.k)->grow*1000}}); }
  J atmMsg(int key) { auto it = atms.find(key); if (it == atms.end()) return J::obj({{"t","atm"}, {"key",key}, {"rem",-1}}); return J::obj({{"t","atm"}, {"key",key}, {"rem",std::max(0., it->second-env.now())}}); }
  static J pub(const Player& p) { return J::obj({{"id",p.id}, {"name",p.name}, {"flag",p.flag}, {"s",p.s}, {"wear",wornJ(p.prof->worn)}}); }
  void wear(const Player& p) { dirty = true; cast(J::obj({{"t","wear"}, {"id",p.id}, {"wear",wornJ(p.prof->worn)}})); }
  void bag(Player& p) { auto& w = p.prof->worn; bool off = false; for (auto it = w.begin(); it != w.end();) if (!p.prof->inv.count(it->second)) { it = w.erase(it); off = true; } else ++it; if (off) wear(p); dirty = true; env.send(p.id, J::obj({{"t","inv"}, {"inv",bagJ(p.prof->inv)}, {"gems",p.prof->gems}})); }
  int rest(int i, int j) { while (j < WH-1 && !solid(at(i, j+1))) j++; return (j+1)*T-7; }
  void drop(int i, int j, int it, int n, double x = -1) {
    touched = true; Drop d{nextDrop++, it, n, x >= 0 ? x : i*T+16+std::round(env.rand()*18-9), double(rest(i, j)), j*T+16.0, env.now()}; drops[d.id] = d; cast(J::obj({{"t","drop"}, {"d",dropJ(d)}}));
    if (drops.size() > 500) { int old = drops.begin()->first; drops.erase(old); cast(J::obj({{"t","take"}, {"d",old}})); }
  }
  void resettle(int i) { for (auto& [id, d] : drops) if (fdiv(d.x) == i) { int j = fdiv(d.y); if (solid(at(i, j))) continue; double y = rest(i, j); if (y != d.y) { d.from = d.y; d.y = y; cast(J::obj({{"t","drop"}, {"d",dropJ(d)}})); } } }
  void gems(int i, int j, int max, double chance) { if (env.rand() < chance) drop(i, j, GEM, 1+pick(max)); }
  void hit(Player& p, int i, int j) {
    const int key = j*WW+i; const double now = env.now(); auto tr = trees.find(key); const bool tree = tr != trees.end(), wall = !tree && !map[key]; const int k = tree ? tr->second.k : map[key] ? map[key] : bg[key]; if (!k) return; const Item& I = *item(k);
    if (!tree && !I.grow && !I.lock && k != ATM && !isDecorBlock(k)) { if (k == BEDROCK) say(p, "Ana kaya kırılamaz"); return; }
    if (!tree && !wall && trees.count(key-WW)) return say(p, "Önce üstündeki ağacı kaldır");
    if (tree && tr->second.end <= now) { int n = tr->second.n; trees.erase(tr); cast(J::obj({{"t","tree"}, {"key",key}, {"k",0}, {"by",p.id}, {"harvest",k}})); drop(i, j, k, n); if (env.rand() < .3) drop(i, j, SEED+k, 1); gems(i, j, I.gem+5, .9); dirty = true; return; }
    if (!tree && !wall && k == ATM) {
      auto atIt = atms.find(key); if (atIt == atms.end()) atIt = atms.emplace(key, now+ATM_CD).first;
      if (atIt->second <= now) { atIt->second = now+ATM_CD; dmg.erase(key); dirty = touched = true; cast(atmMsg(key)); drop(i, j, GEM, ATM_GEMS); say(p, "ATM 560 gem verdi!"); return; }
    }
    auto old = dmg.find(key); auto hand = p.prof->worn.find("hand"); const int power = hand == p.prof->worn.end() ? 1 : hand->second == DIAMOND_SWORD ? 4 : hand->second == XMAS_PICKAXE ? 3 : hand->second == PICKAXE ? 2 : 1; const int n = (old != dmg.end() && now-old->second.at < 4000 ? old->second.n : 0)+power, hp = tree ? 4 : I.hp;
    if (n < hp) { dmg[key] = {n, now}; return cast(J::obj({{"t","dmg"}, {"key",key}, {"n",n}, {"hp",hp}, {"k",k}, {"by",p.id}})); }
    dmg.erase(key); dirty = touched = true;
    if (tree) { trees.erase(tr); cast(J::obj({{"t","tree"}, {"key",key}, {"k",0}, {"harvest",k}})); if (env.rand() < .5) drop(i, j, SEED+k, 1); return; }
    if (wall) { bg[key] = 0; cast(J::obj({{"t","bg"}, {"key",key}, {"k",0}, {"was",k}, {"by",p.id}})); if (env.rand() < .2) drop(i, j, SEED+k, 1); if (env.rand() < .2) drop(i, j, k, 1); return gems(i, j, 3, .6); }
    map[key] = 0; cast(J::obj({{"t","tile"}, {"key",key}, {"k",0}, {"was",k}, {"by",p.id}})); resettle(i);
    if (k == ATM) { atms.erase(key); cast(atmMsg(key)); return drop(i, j, k, 1); }
    if (k == XMAS_BLOCK) {
      if (env.rand() < .03) {
        drop(i, j, GEM, 50000);
        cast(J::obj({{"t","xmas"}, {"key",key}, {"win",true}, {"by",p.id}}));
        say(p, "YOU WIN! +50.000 gem!");
      } else {
        cast(J::obj({{"t","xmas"}, {"key",key}, {"win",false}, {"by",p.id}}));
        say(p, "No Prize");
      }
      return;
    }
    if (isDecorBlock(k)) return drop(i, j, k, 1);
    if (I.lock) { ownerToken.clear(); ownerName.clear(); cast(J::obj({{"t","owner"}})); return drop(i, j, k, 1); }
    if (env.rand() < .27) drop(i, j, SEED+k, 1);
    if (env.rand() < .25) drop(i, j, k, 1);
    if (k == SUGARCANE || k == CHANDELIER) { if (env.rand() < .95) drop(i, j, GEM, std::max(1, I.gem/2)+pick(std::max(1, I.gem/2))); }
    else gems(i, j, I.gem, .85);
  }
  void use(Player& p, int i, int j, int it) {
    if (!isItem(it) || !count(p, it) || it > GEAR) return; const int key = j*WW+i; const double now = env.now(); auto tr = trees.find(key); auto spend = [&] { take(p, it, 1); bag(p); };
    if (it > SEED) { const int k = it-SEED;
      if (tr != trees.end()) { Tree& t = tr->second;
        if (t.end <= now) return say(p, "Bu ağaç büyümüş, önce topla"); if (t.mixed) return say(p, "Bu ağaç zaten karıştırılmış");
        const int r = mix(t.k, k); if (!r) return say(p, t.k == k ? "Farklı bir tohumla karıştır" : "Bu iki tohum karışmıyor");
        t = {r, now+item(r)->grow*1000., t.n, true}; say(p, std::string("Karıştı: ")+item(r)->name+" ağacı!");
      } else { if (map[key]) return; if (!solid(at(i, j+1))) return say(p, "Tohum bir bloğun üstüne ekilir"); trees[key] = {k, now+item(k)->grow*1000., 2+pick(4), false}; }
      touched = true; cast(treeMsg(key)); return spend(); }
    const Item& I = *item(it); if (map[key] || tr != trees.end() || (I.bg && bg[key])) return;
    if (I.lock && name == "START") return say(p, "START herkese açık, kilitlenemez. Kendi dünyanı aç!");
    if (I.lock && !ownerToken.empty()) return say(p, "Bu dünyanın zaten bir kilidi var");
    bool held = false; for (auto [a, b] : {std::pair{1,0},{-1,0},{0,1},{0,-1}}) { int x = i+a, y = j+b; if (at(x, y) || (x>=0 && x<WW && y>=0 && y<WH && bg[y*WW+x])) held = true; } if (!held) return;
    if (I.bg) { bg[key] = it; touched = true; dmg.erase(key); cast(J::obj({{"t","bg"}, {"key",key}, {"k",it}})); return spend(); }
    for (auto& [id, q] : players) if (i*T < q.x+9 && i*T+T > q.x-9 && j*T < q.y-.5 && j*T+T > q.y-29) return;
    map[key] = it; dmg.erase(key); touched = true; cast(J::obj({{"t","tile"}, {"key",key}, {"k",it}})); spend();
    if (it == ATM) { atms[key] = now+ATM_CD; cast(atmMsg(key)); }
    if (I.lock) { ownerToken = p.token; ownerName = p.name; for (auto& q : players) env.send(q.first, J::obj({{"t","owner"}, {"name",p.name}, {"mine",q.first == p.id}})); }
  }
};

// Everything outside a single world: who is connected, which worlds exist, shared profiles.
class Hub {
 public:
  struct Conn { std::string token, name, flag; World* world = nullptr; };
  Env env; Profiles profiles; std::map<std::string, std::unique_ptr<World>> worlds; std::map<int, Conn> conns; bool changed = false;
  Hub(Env e, const J& save = J()) : env(std::move(e)) {
    for (auto& [t, v] : save["profiles"].o) { auto p = std::make_shared<Profile>(); p->gems = v["gems"].i(); p->seen = v["seen"].num(); for (auto& [k, n] : v["inv"].o) { int id = atoi(k.c_str()); if (isItem(id) && n.i() > 0) p->inv[id] = std::min(MAX, n.i()); } for (auto& [k, n] : v["worn"].o) if (n.i() > GEAR && isItem(n.i()) && k == item(n.i())->wear) p->worn[k] = n.i(); profiles[t] = p; }
    if (save["worlds"]) for (auto& [n, w] : save["worlds"].o) worlds[n] = std::make_unique<World>(env, profiles, n, w); else if (save["map"]) worlds["START"] = std::make_unique<World>(env, profiles, "START", save);
  }
  Hub(const Hub&) = delete;
  bool dirty() const { if (changed) return true; for (auto& w : worlds) if (w.second->dirty) return true; return false; }
  void saved() { changed = false; for (auto& w : worlds) w.second->dirty = false; }
  J save() const { J p = J::obj(), w = J::obj(); for (auto& [t, v] : profiles) p.o.push_back({t, J::obj({{"inv",bagJ(v->inv)}, {"gems",v->gems}, {"seen",v->seen}, {"worn",wornJ(v->worn)}})}); for (auto& [n, v] : worlds) if (v->touched) w.o.push_back({n, v->save()}); return J::obj({{"profiles",p}, {"worlds",w}}); }
  void leave(int id) { out(id); conns.erase(id); }
  void tick() { for (auto& w : worlds) if (!w.second->players.empty()) w.second->tick(); }
  void handle(int id, const J& m) {
    const std::string& t = m["t"].s; auto it = conns.find(id);
    if (t == "hi") { if (it != conns.end()) return; std::string token = m["token"].s; std::set<std::string> names; bool taken = false; for (auto& c : conns) { names.insert(c.second.name); taken |= c.second.token == token; }
      if (taken || !goodToken(token)) token = newToken(); std::string name = "Guest"; for (int n = 2; names.count(name); n++) name = "Guest"+std::to_string(n);
      conns[id] = {token, name, m["flag"].s}; env.send(id, J::obj({{"t","hello"}, {"token",token}, {"name",name}})); env.send(id, catalogJ()); return lobby(id); }
    if (it == conns.end()) return; Conn& c = it->second;
    if (t == "enter") { std::string n = m["w"].s; bool ok = !n.empty() && n.size() <= 16; for (char& q : n) { if (q >= 'a' && q <= 'z') q -= 32; if (!((q >= 'A' && q <= 'Z') || (q >= '0' && q <= '9'))) ok = false; }
      if (!ok) return env.send(id, J::obj({{"t","msg"}, {"s","Dünya adı harf ve rakamdan oluşmalı"}}));
      if (!worlds.count(n) && worlds.size() >= 200) return env.send(id, J::obj({{"t","msg"}, {"s","Sunucuda yeni dünya için yer yok"}}));
      out(id); auto& w = worlds[n]; if (!w) w = std::make_unique<World>(env, profiles, n); c.world = w.get(); return w->join(id, c.token, c.flag, c.name); }
    if (t == "exit" || t == "lobby") { if (t == "exit") out(id); return lobby(id); }
    if (t == "flag") c.flag = m["flag"].s;
    if (c.world) c.world->handle(id, m);
  }
 private:
  void out(int id) { auto it = conns.find(id); if (it == conns.end() || !it->second.world) return; World* w = it->second.world; it->second.world = nullptr; w->leave(id); changed |= w->dirty; if (w->players.empty() && !w->touched) worlds.erase(w->name); }
  void lobby(int id) { std::vector<World*> l; for (auto& w : worlds) if (!w.second->players.empty() || w.first == "START") l.push_back(w.second.get()); std::stable_sort(l.begin(), l.end(), [](World* a, World* b) { return a->players.size() > b->players.size(); });
    J a = J::arr(); bool start = false; for (auto* w : l) { if (a.a.size() >= 12) break; J e = J::obj({{"n",w->name}, {"c",int(w->players.size())}}); if (!w->ownerToken.empty()) e.set("o", w->ownerName); a.push(e); start |= w->name == "START"; } if (!start) a.push(J::obj({{"n","START"}, {"c",0}})); env.send(id, J::obj({{"t","lobby"}, {"l",a}})); }
};
}
