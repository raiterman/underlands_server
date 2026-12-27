// World rules. The server runs this for everyone; the game runs the same code when playing offline.
// Messages and the save file match the browser version, so both can share a server and a world.
#pragma once
#include "json.hpp"
#include "sha256.hpp"
#include <algorithm>
#include <functional>
#include <map>
#include <memory>
#include <random>
#include <set>

namespace sim {
// World size in blocks, ground level at the entrance and the entrance's column. Only a client talking to an
// older server (100 x 40 worlds) and the tests ever change these.
inline int WW = 200, WH = 64, GY = 30, SPAWN = 100;
constexpr int OLD_W = 100, OLD_H = 40, OLD_GY = 18, OLD_SPAWN = 50;
inline void worldSize(bool old) { WW = old ? OLD_W : 200; WH = old ? OLD_H : 64; GY = old ? OLD_GY : 30; SPAWN = old ? OLD_SPAWN : 100; }
constexpr int T = 32, DOOR = 13, BEDROCK = 4, LAVA = 18, LOCK = 20, ATM = 21, XMAS_BLOCK = 22, EMERALD_BLK = 23, SAPPHIRE_BLK = 24, NEON_BLK = 25, ROYAL_BLK = 26, CANDY_BLK = 27, SUGARCANE = 28, CHANDELIER = 29, PLATFORM = 30, GOLD_PLATFORM = 31, BANK_PLATFORM = 32, VELVET = 33, VAULT = 34, ENTRANCE = 35, ROULETTE = 36, MUSICBOX = 37, PLATINUM = 38, LOVE = 39, FURNACE = 40, CRYSTAL = 41, GLASS = 14, LAMP = 16, CAVE = 17, SEED = 100, GEAR = 200, MAX = 200, GEM = -1;
constexpr int PICKAXE = 201, CROWN = 202, WINGS = 203, XMAS_PICKAXE = 210, GOLD_ARMOR = 215, DIAMOND_SWORD = 218, GOLD_WINGS = 219, DEVIL_WINGS = 220, DOG = 221, CAT = 222, DRAGON = 223, PENGUIN = 224, SLIME = 225, NEVER = 1<<30, ATM_GEMS = 560;
constexpr double ATM_CD = 86400000.0, SPIN_MS = 3200, CRYSTAL_CHANCE = .15; constexpr int PLATINUM_WORTH = 100, FURNACE_LOVE = 200;
inline const char* const TUNES[] = {"Morning Walk","Crystal Cave","Casino Night","Forest Dance","Moonlight","Pirate Song"};
constexpr int NTUNES = 6;
inline bool redPocket(int n) { static const std::set<int> R{1,3,5,7,9,12,14,16,18,19,21,23,25,27,30,32,34,36}; return R.count(n); }

// hp = punches, grow = seconds, gem = most gems one break can give, c = [main, dark, light]
struct Item { int id; const char* name; const char* img; int hp, grow, gem; unsigned c[3]; const char* info = ""; bool bg = false, lock = false; const char* wear = nullptr; int rare = 0; };
inline const Item ITEMS[] = {
  {1,"Dirt","dirt",3,15,6,{0xad6020,0x8c401c,0xc88830}}, {2,"Rock","stone",5,25,10,{0x747c87,0x5c646f,0xa4acb4}}, {3,"Wood","wood",4,60,18,{0xbd8240,0x5a3413,0xdba45c}},
  {4,"Bedrock","bedrock",NEVER,0,0,{}}, {5,"Sand","sand",2,35,10,{0xe2be6c,0xb08440,0xf6dc94}}, {6,"Brick","brick",5,75,24,{0xb8463a,0x8a2c24,0xcdb8a4}},
  {7,"Log","log",4,45,14,{0x6f4524,0x472a14,0x8e5c32}}, {8,"Leaf","leaves",2,50,12,{0x2c8a1c,0x0c4a12,0x7fdc34}}, {9,"Ice","ice",3,120,35,{0xa0dcf4,0x5aa4cc,0xeafcff}},
  {10,"Snow","snow",2,90,25,{0xeaf0fa,0xa0b4d0,0xffffff}}, {11,"Gold Ore","gold",6,240,80,{0xf4c020,0xb0740c,0xfff08c}}, {12,"Ruby Ore","ruby",7,420,160,{0xe02c4c,0x8c1030,0xff9cac}},
  {13,"Door","door",NEVER,0,0,{}}, {14,"Glass","glass",2,150,40,{0xa8dcec,0x5c9cb4,0xf0fcff}}, {15,"Marble","marble",5,180,50,{0xe4e0dc,0xa49c9c,0xffffff}},
  {16,"Lantern","lantern",3,300,110,{0xffc040,0x5a3413,0xfff4b0}}, {17,"Cave Wall","cave",3,30,5,{0x4a2a1c,0x2c1810,0x6a4030},"A wall that fills the space behind blocks.",true}, {18,"Lava","lava",4,100,30,{0xf06414,0xa01c08,0xffd040}},
  {20,"World Lock","lock",6,0,0,{0xf4c020,0xb0740c,0xfff29c},"Place it in a world to make it yours. Nobody else can build or break there.",false,true},
  {21,"ATM","atm",6,0,0,{0x2a66b0,0x163868,0x78c8ff},"Pays 560 gems every 24 hours. Punch it when it is ready."},
  {22,"Holiday Gem","xmas_gem",4,0,0,{0xe02840,0x801020,0xffe880},"3% chance of 50,000 gems when broken! The block does not drop back."},
  {23,"Emerald Block","emerald_blk",5,0,0,{0x1aa858,0x0a3820,0x56f098},"A precious decorative block from the Emerald Pack."},
  {24,"Sapphire Block","sapphire_blk",5,0,0,{0x1c58c8,0x0a1c48,0x58a8ff},"A deep blue block from the Sapphire Pack."},
  {25,"Neon Block","neon_blk",3,0,0,{0x20f8ff,0x181432,0xff28c8},"A neon block that glows in the dark."},
  {26,"Golden Frame","royal_blk",4,0,0,{0xffd84a,0x5c1028,0xffe880},"A gold-trimmed block from the Royal Pack."},
  {27,"Candy Block","candy_blk",3,0,0,{0xe0283c,0x601018,0xfff8f8},"A sweet striped candy block."},
  {28,"Sugarcane","sugarcane",3,25,65,{0x58c838,0x2c781c,0xa8f470},"Grows fast and drops plenty of gems!"},
  {29,"Chandelier","chandelier",5,60,220,{0xffd84a,0x8a580c,0xfff8b0},"The legendary farmable! Drops loads of gems and gives off light."},
  {30,"Wooden Platform","platform",2,0,0,{0xbd8240,0x5a3413,0xdba45c},"Jump up through it and stand on top. Press down to drop through."}, {31,"Golden Platform","gold_platform",3,0,0,{0xf4c020,0xb0740c,0xfff29c},"A gilded platform that suits chandeliers. Jump up through it."}, {32,"Bank Platform","bank_platform",3,0,0,{0x4c78b0,0x203c68,0x9cd0f4},"A steel platform for ATM corners. Jump up through it."},
  {33,"Velvet Wall","velvet",3,0,0,{0xa82040,0x64102c,0xf4c020},"Red wallpaper with a gold pattern, made to go behind chandeliers.",true}, {34,"Vault Wall","vault",3,0,0,{0x40587c,0x24344c,0x88a8cc},"A steel vault wall, made to go behind ATMs.",true},
  {35,"Entrance Door","entrance",4,0,0,{0x3c84d8,0x1c4080,0xa8dcff},"Place it anywhere. Use the wrench to set its ID and destination, then press up in front of it to go through."}, {36,"Roulette Wheel","roulette",6,0,0,{0xc02838,0x143c28,0xf4c020},"Punch it to spin. It stops on a number from 0 to 36 and everyone sees the result."}, {37,"Music Box","musicbox",4,0,0,{0x9c5c2c,0x50280c,0xf4c020},"Use the wrench to pick a song. Everyone nearby will hear it."},
  {38,"Platinum Lock","platlock",10,0,0,{0xb8d8ec,0x5c7c98,0xffffff},"Worth 100 World Locks. Double-tap it in your inventory to turn it back into them. Locks a world too.",false,true},
  {39,"Golden Love Block","love",4,0,0,{0xffc82c,0xb0740c,0xff6c98},"Break it for a 15% chance of a Golden Love Crystal. The block does not drop back. A furnace needs 200 of these."},
  {40,"Furnace","furnace",6,0,0,{0x747c87,0x3c444f,0xff9020},"Drop items into it, then use the wrench to close it. 200 Golden Love Blocks, 1 Golden Love Crystal and 1 Angel Wings become Golden Angel Wings."},
  {41,"Golden Love Crystal","love_crystal",3,0,0,{0xffd84a,0xc87810,0xfff8b0},"A golden heart that breaks out of Golden Love Blocks. A furnace turns it into something great."},
  {201,"Golden Pickaxe",0,0,0,0,{},"Breaks blocks twice as fast and throws stars with every hit.",false,false,"hand",80}, {202,"King's Crown",0,0,0,0,{},"A golden crown that shines on your head.",false,false,"head",120},
  {203,"Angel Wings",0,0,0,0,{},"Lets you jump once more in mid-air.",false,false,"back",200}, {204,"Red Cap",0,0,0,0,{},"A red cap with a visor.",false,false,"head",15},
  {205,"Sunglasses",0,0,0,0,{},"Cool shades with pitch-black lenses.",false,false,"face",30}, {206,"Red T-Shirt",0,0,0,0,{},"A short-sleeved red t-shirt.",false,false,"shirt",12},
  {207,"Blue T-Shirt",0,0,0,0,{},"A short-sleeved blue t-shirt.",false,false,"shirt",12}, {208,"Jeans",0,0,0,0,{},"Sturdy blue denim.",false,false,"pants",14}, {209,"Leather Boots",0,0,0,0,{},"Dark brown boots.",false,false,"feet",16},
  {210,"Holiday Pickaxe",0,0,0,0,{},"A very rare holiday pickaxe! Breaks blocks 3 times faster and throws stars.",false,false,"hand",500},
  {211,"Pirate Hat",0,0,0,0,{},"A black pirate hat with gold trim.",false,false,"head",90},
  {212,"Cyber Visor",0,0,0,0,{},"Glowing neon cyber glasses.",false,false,"face",180},
  {213,"Emerald Cape",0,0,0,0,{},"A noble emerald green cape.",false,false,"back",350},
  {214,"Purple Hoodie",0,0,0,0,{},"A comfy purple hoodie.",false,false,"shirt",45},
  {215,"Golden Armor",0,0,0,0,{},"A shining breastplate of pure gold.",false,false,"shirt",260},
  {216,"Golden Pants",0,0,0,0,{},"Sturdy gold-plated pants.",false,false,"pants",240},
  {217,"Flame Boots",0,0,0,0,{},"Boots that glow like fire.",false,false,"feet",300},
  {218,"Diamond Sword",0,0,0,0,{},"The legendary diamond sword! Breaks blocks 4 times faster and throws stars.",false,false,"hand",600},
  {219,"Golden Angel Wings",0,0,0,0,{},"Angel wings with solid gold feathers. Lets you jump once more in mid-air.",false,false,"back",420}, {220,"Devil Wings",0,0,0,0,{},"Crimson devil wings. Lets you jump once more in mid-air.",false,false,"back",400},
  {221,"Dog Leash",0,0,0,0,{},"A loyal dog runs along at the end of this leash.",false,false,"pet",90}, {222,"Cat Leash",0,0,0,0,{},"A cat follows at the end of this leash, when it feels like it.",false,false,"pet",95}, {223,"Baby Dragon Leash",0,0,0,0,{},"A baby dragon flies beside you on this leash.",false,false,"pet",380}, {224,"Penguin Leash",0,0,0,0,{},"A penguin waddles along at the end of this leash.",false,false,"pet",150}, {225,"Slime Leash",0,0,0,0,{},"A slime bounces along at the end of this leash.",false,false,"pet",120},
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
  {"platform","pack",20,30,20},{"gold_platform","pack",60,31,20},{"bank_platform","pack",60,32,20},{"velvet","pack",80,33,25},{"vault","pack",80,34,25},
  {"love_pack","pack",500,39,25},{"furnace","fun",2500,40,1},
  {"entrance","fun",150,35,1},{"musicbox","fun",1500,37,1},{"roulette","fun",2500,36,1},
  {"gold_wings","one",150000,219,1},{"devil_wings","one",120000,220,1},
  {"dog","pet",5000,221,1},{"cat","pet",5000,222,1},{"penguin","pet",9000,224,1},{"slime","pet",7000,225,1},{"dragon","pet",60000,223,1},
  {"cap","wear",15,204,1},{"shades","wear",20,205,1},{"red","wear",12,206,1},{"blue","wear",12,207,1},{"jeans","wear",14,208,1},{"boots","wear",10,209,1},
  {"hoodie","wear",1200,214,1},{"pirate","wear",2500,211,1},{"visor","wear",6000,212,1},{"cape","wear",12000,213,1},{"gold_armor","wear",15000,215,1},{"gold_pants","wear",12000,216,1},{"flame_boots","wear",18000,217,1},
};
// gem packs sold through Steam, prices in US cents; Steam converts them to the player's currency
struct Pack { const char* id; const char* name; int gems, cents; };
inline const Pack PACKS[] = {{"g1","Pocketful of Gems",10000,99},{"g2","Bag of Gems",55000,499},{"g3","Chest of Gems",120000,999},{"g4","Mountain of Gems",260000,1999}};
inline J packsJ() { J l = J::arr(); for (auto& k : PACKS) l.push(J::obj({{"id",k.id}, {"name",k.name}, {"gems",k.gems}, {"cents",k.cents}})); return J::obj({{"t","packs"}, {"l",l}}); }
inline int mix(int a, int b) { for (auto& r : RECIPES) if ((r[0]==a && r[1]==b) || (r[0]==b && r[1]==a)) return r[2]; return 0; }
inline bool isSeed(int n) { return n > SEED && n < GEAR; }
inline bool isDecorBlock(int k) { return (k >= XMAS_BLOCK && k <= CANDY_BLK) || (k >= PLATFORM && k <= CRYSTAL && k != PLATINUM); }
inline bool isPlatform(int k) { return k >= PLATFORM && k <= BANK_PLATFORM; }
inline bool isWings(int k) { return k == WINGS || k == GOLD_WINGS || k == DEVIL_WINGS; }
inline bool isItem(int n) { const Item* i = item(isSeed(n) ? n-SEED : n); return i && (n > GEAR ? i->wear != nullptr : n > SEED ? i->grow > 0 : i->grow > 0 || i->lock || i->id == ATM || isDecorBlock(i->id)); }
inline J catalogJ() {
  J its = J::arr(), sh = J::arr();
  for (auto& I : ITEMS) {
    J c = J::list({int(I.c[0]), int(I.c[1]), int(I.c[2])});
    bool glow = I.id == LAMP || I.id == LAVA || I.id == XMAS_BLOCK || I.id == NEON_BLK || I.id == CHANDELIER || I.id == CRYSTAL;
    int power = I.id == DIAMOND_SWORD ? 4 : I.id == XMAS_PICKAXE ? 3 : I.id == PICKAXE ? 2 : 1;
    J o = J::obj({{"id",I.id}, {"name",I.name}, {"img",I.img ? I.img : ""}, {"hp",I.hp}, {"grow",I.grow}, {"gem",I.gem},
      {"c",c}, {"info",I.info ? I.info : ""}, {"bg",I.bg}, {"lock",I.lock}, {"wear",I.wear ? I.wear : ""},
      {"rare",I.rare}, {"decor",isDecorBlock(I.id)}, {"glow",glow}, {"power",power}});
    its.push(o);
  }
  for (auto& O : SHOP) {
    const Item* I = O.item ? item(O.item) : nullptr;
    const char* title = O.item == ATM ? "ATM Pack" : O.item == XMAS_BLOCK ? "Holiday Pack" : O.item == SUGARCANE ? "Sugarcane Pack" : O.item == CHANDELIER ? "Chandelier Pack" : O.item == EMERALD_BLK ? "Emerald Pack" : O.item == SAPPHIRE_BLK ? "Sapphire Pack" : O.item == NEON_BLK ? "Neon Pack" : O.item == ROYAL_BLK ? "Royal Pack" : O.item == CANDY_BLK ? "Candy Pack" : I ? I->name : "Seed Pack";
    const char* info = O.seeds ? "Contains 5 random seeds: dirt, rock, sand, log or leaf." : O.item == XMAS_BLOCK ? "Contains 50 Holiday Gems (3% chance of a Holiday Pickaxe). Each block has a 3% chance of 50,000 gems!" : O.item == ROYAL_BLK ? "Contains 25 Golden Frames. 5% chance of Golden Armor!" : (I && I->info && *I->info) ? I->info : "A block, ready to place.";
    bool gold = O.item == PICKAXE || O.item == XMAS_BLOCK || O.item == DIAMOND_SWORD || O.item == ROYAL_BLK || O.item == CHANDELIER || O.item == GOLD_WINGS || O.item == LOVE;
    sh.push(J::obj({{"id",O.id}, {"cat",O.cat}, {"price",O.price}, {"item",O.item}, {"count",O.count}, {"seeds",O.seeds},
      {"rareItem",O.rareItem}, {"rareChance",O.rareChance}, {"title",title}, {"info",info}, {"gold",gold}}));
  }
  return J::obj({{"t","catalog"}, {"items",its}, {"shop",sh}});
}
inline bool solid(int k) { return k > 0 && k != DOOR && k != ENTRANCE && !isPlatform(k); }
inline int fdiv(double v) { return int(std::floor(v/T)); }

using Map = std::vector<unsigned char>;
struct Tree { int k; double end; int n; bool mixed; };
struct Drop { int id, item, n; double x, y, from, born; };
struct Profile { std::map<int,int> inv; int gems = 0; double seen = 0; int lv = 1, xp = 0; double made = 0, played = 0; std::string name, nick = ""; std::map<std::string,int> worn; bool mod = false; double mute = 0;   // nick = name fixed by the admin
  bool blank() const { return !gems && inv.empty() && lv < 2 && !xp && nick.empty() && !mod && !mute; } };
using Profiles = std::map<std::string, std::shared_ptr<Profile>>;
inline int xpNeed(int lv) { return 50*(lv*lv+2); }   // to get from this level to the next
struct Player { int id; std::string token, name, flag; std::shared_ptr<Profile> prof; double x, y, cool = 0, talk = 0, told = 0; J s = J(); bool moved = false, hidden = false; };   // hidden = a moderator nobody else sees
struct Env { std::function<void(int, const J&)> send; std::function<double()> now, rand; };

inline bool goodToken(const std::string& t) { if (t.size() < 16 || t.size() > 64) return false; for (char c : t) if (!isalnum((unsigned char)c) && c != '-') return false; return true; }
inline std::string newToken() { static std::random_device rd; std::string s; char b[9]; for (int i = 0; i < 4; i++) { snprintf(b, 9, "%08x", unsigned(rd())); s += b; } return s; }
inline J bagJ(const std::map<int,int>& m) { J o = J::obj(); for (auto& [k, n] : m) o.set(std::to_string(k), n); return o; }
inline J wornJ(const std::map<std::string,int>& m) { J o = J::obj(); for (auto& [k, n] : m) o.set(k, n); return o; }

// puts something from the store into a bag; returns why it cannot, or nothing
inline std::string deliver(Profile& p, const Offer& o, Env& env, std::map<int,int>& got) {
  auto have = [&](int k) { auto i = p.inv.find(k); return i == p.inv.end() ? 0 : i->second; }; auto give = [&](int k, int n) { p.inv[k] = std::min(MAX, have(k)+n); got[k] += n; if (const char* w = k > GEAR ? item(k)->wear : nullptr) p.worn[w] = k; };
  if (o.item && item(o.item)->wear && have(o.item)) return "You already own this item"; if (o.item && have(o.item)+o.count > MAX) return "Your inventory is full";
  if (o.item) give(o.item, o.count); else for (int n = 0; n < o.seeds; n++) { static const int L[] = {1,2,5,7,8}; give(SEED+L[std::min(4, int(env.rand()*5))], 1); }
  if (o.rareItem && !have(o.rareItem) && env.rand() < o.rareChance) give(o.rareItem, 1); return ""; }

class World {
 public:
  std::string name; Env& env; Profiles& profiles; Map map, bg; bool dirty = false, touched = false;
  std::string ownerToken, ownerName; std::map<int, Player> players; std::map<int, Tree> trees; std::map<int, double> atms; std::map<int, Drop> drops; int nextDrop = 1;
  struct Gate { std::string label, id, to; bool open = true; }; std::map<int, Gate> gates;   // doors people place; `to` is "id", "WORLD" or "WORLD:id"
  struct Tune { int n; double at; }; std::map<int, Tune> tunes; struct Spin { int n = -1; double end = 0; int by = 0; }; std::map<int, Spin> spins;
  struct Friend { int n; std::string token, name; }; std::vector<Friend> access; int nextFriend = 1;   // who else may build under the world lock
  // Two people swapping things. Stage 1: both fill their side, stage 2: both look once more. Every change bumps v and takes both back to stage 1.
  struct Trade { int who[2]; int stage = 1, v = 1; std::map<int,int> items[2]; bool ok[2] = {false, false}; };
  std::vector<Trade> trades; struct Ask { int to; double at; }; std::map<int, Ask> asks;
  static constexpr int TRADE_SLOTS = 4, FRIENDS = 20; static constexpr double ASK_MS = 20000;
  struct Hurt { int n; double at; }; std::map<int, Hurt> dmg;

  World(Env& e, Profiles& p, std::string n, const J& save = J()) : name(std::move(n)), env(e), profiles(p) {
    // a world from before worlds grew: it moves unchanged into the middle of new land, entrance on entrance
    const bool grow = WW != OLD_W && packed(save["map"]) == OLD_W*OLD_H; const int ox = SPAWN-OLD_SPAWN, oy = GY-OLD_GY; auto place = [&](int key) { return grow && key >= 0 && key < OLD_W*OLD_H ? (key/OLD_W+oy)*WW+key%OLD_W+ox : grow ? -1 : key; };
    if (grow) { Map m, b; generate(OLD_SPAWN+1); if (!unpack(save["map"], m, OLD_W*OLD_H)) return; if (!unpack(save["bg"], b, OLD_W*OLD_H)) { b.assign(OLD_W*OLD_H, 0); std::fill(b.begin()+OLD_GY*OLD_W, b.end(), CAVE); }
      for (int x = 0; x < OLD_W; x++) { for (int y = 0; y < oy; y++) map[y*WW+x+ox] = bg[y*WW+x+ox] = 0; for (int y = 0; y < OLD_H; y++) { const int k = y*OLD_W+x; if (y >= OLD_H-2 && m[k] == BEDROCK) continue; map[place(k)] = m[k]; bg[place(k)] = b[k]; } } }
    else if (!unpack(save["map"], map)) { generate(); return; }
    touched = true; if (!grow && !unpack(save["bg"], bg)) { bg.assign(WW*WH, 0); std::fill(bg.begin()+GY*WW, bg.end(), CAVE); }
    ownerToken = save["owner"]["token"].s; ownerName = save["owner"]["name"].s;
    if (!ownerToken.empty()) for (auto& f : save["owner"]["access"].a) if (goodToken(f["token"].s) && int(access.size()) < FRIENDS) access.push_back({nextFriend++, f["token"].s, f["name"].s});
    for (auto& t : save["trees"].a) if (t.a.size() == 2) { int k = t.a[1]["k"].i(), key = place(t.a[0].i(-1)); if (key >= 0 && key < WW*WH && item(k) && item(k)->grow) trees[key] = {k, t.a[1]["end"].num(), t.a[1]["n"].i(2), t.a[1]["mixed"].yes()}; }
    for (auto& a : save["atms"].a) if (a.a.size() == 2) { int key = place(a.a[0].i(-1)); if (key >= 0 && key < WW*WH && map[key] == ATM) atms[key] = a.a[1].num(); }
    for (int key = 0; key < WW*WH; key++) if (map[key] == ATM && !atms.count(key)) atms[key] = env.now()+ATM_CD;
    for (auto& g : save["gates"].a) if (g.a.size() == 2) { int key = place(g.a[0].i(-1)); if (key >= 0 && key < WW*WH && map[key] == ENTRANCE) gates[key] = {clean(g.a[1]["label"].s, 24), doorId(g.a[1]["id"].s), target(g.a[1]["to"].s), g.a[1]["open"].yes()}; }
    for (auto& g : save["tunes"].a) if (g.a.size() == 2) { int key = place(g.a[0].i(-1)), n = g.a[1].i(); if (key >= 0 && key < WW*WH && map[key] == MUSICBOX && n > 0 && n <= NTUNES) tunes[key] = {n, env.now()}; }
    for (auto& d : save["drops"].a) { int it = d["item"].t == J::Str ? GEM : d["item"].i(); if (it != GEM && !isItem(it)) continue; Drop q{d["id"].i(), it, d["n"].i(1), d["x"].num(), d["y"].num(), d["from"].num(), d["born"].num()}; if (grow) { q.x += ox*T; q.y += oy*T; q.from += oy*T; } drops[q.id] = q; nextDrop = std::max(nextDrop, q.id+1); }
  }
  J save() const {
    J o = J::obj({{"map", pack(map)}, {"bg", pack(bg)}, {"owner", ownerJ()}}), t = J::arr(), a = J::arr(), d = J::arr();
    for (auto& [k, v] : trees) t.push(J::list({k, J::obj({{"k", v.k}, {"end", v.end}, {"n", v.n}, {"mixed", v.mixed}})}));
    for (auto& [k, v] : atms) a.push(J::list({k, v}));
    for (auto& [k, v] : drops) d.push(dropJ(v));
    J g = J::arr(), u = J::arr(); for (auto& [k, v] : gates) g.push(J::list({k, J::obj({{"label",v.label}, {"id",v.id}, {"to",v.to}, {"open",v.open}})})); for (auto& [k, v] : tunes) u.push(J::list({k, v.n})); o.set("gates", g); o.set("tunes", u);
    o.set("trees", t); o.set("atms", a); o.set("drops", d); return o;
  }
  J ownerJ() const { if (ownerToken.empty()) return J(); J l = J::arr(); for (auto& f : access) l.push(J::obj({{"token",f.token}, {"name",f.name}})); return J::obj({{"token", ownerToken}, {"name", ownerName}, {"access", l}}); }
  // Level ground around the entrance, then rolling hills, two mountains and valleys, never steeper than a jump. Tunnels run below.
  void generate(int level = 11) {
    bg.assign(WW*WH, 0); map.assign(WW*WH, 0); double p[8]; for (double& v : p) v = env.rand()*6.283; std::vector<int> top(WW, GY);
    if (WW != OLD_W) { const double peak[] = {SPAWN*(.2+env.rand()*.45), SPAWN+(WW-SPAWN)*(.4+env.rand()*.45)};
      for (int x = 0; x < WW; x++) { double h = std::sin(x/13.+p[0])*4.2+std::sin(x/6.1+p[1])*2.1+std::sin(x/2.9+p[2])*.8; for (double q : peak) h += 11*std::exp(-(x-q)*(x-q)/170.); const double u = std::clamp((std::abs(x-SPAWN)-level)/12., 0., 1.); top[x] = GY-int(std::round(std::clamp(h, -8., 17.)*u*u*(3-2*u))); }
      for (int s : {1, -1}) for (int x = SPAWN+s; x >= 0 && x < WW; x += s) top[x] = std::clamp(top[x], top[x-s]-2, top[x-s]+2); }
    for (int x = 0; x < WW; x++) for (int y = top[x]; y < WH; y++) { const double deep = double(y-top[x])/(WH-top[x]), q = env.rand(); auto& k = map[y*WW+x]; bg[y*WW+x] = CAVE;
      k = y >= WH-2 ? BEDROCK : deep > .5 && q < .012 ? 12 : deep > .3 && q < .035 ? 11 : deep > .5 && q < .075 ? LAVA : y > top[x]+1 && q < .1+deep*.3 ? 2 : 1;
      if (WW != OLD_W && y > std::max(top[x], GY)+5 && y < WH-4 && k != LAVA && std::sin(x/6.5+p[3]+1.4*std::sin(y/4.+p[4]))+std::sin(y/3.1+p[5]+std::sin(x/9.+p[6])) > 1.5) k = 0; }
    map[(GY-1)*WW+SPAWN] = DOOR; map[GY*WW+SPAWN] = BEDROCK;
  }
  int at(int i, int j) const { return i<0||i>=WW||j>=WH ? BEDROCK : j<0 ? 0 : map[j*WW+i]; }

  void join(int id, const std::string& token, const std::string& flag, const std::string& nm, const std::string& door = "", bool hidden = false) {
    if (players.count(id)) return;
    auto& prof = profiles[token]; if (!prof) prof = std::make_shared<Profile>(); prof->seen = env.now(); if (prof->made <= 0) prof->made = prof->seen; prof->name = nm;
    Player p{id, token, nm, flag == "az" ? "az" : "tr", prof, SPAWN*T+16.0, GY*T*1.0}; int via = door.empty() ? -1 : findGate(door, token); if (via >= 0) { p.x = via%WW*T+16; p.y = via/WW*T+T; } p.s = J::list({p.x, p.y, 0, 0, 0, 1, "", 0, 0});
    p.hidden = hidden && prof->mod; if (!p.hidden) cast(J::obj({{"t","join"}, {"p", pub(p)}}));
    J m = J::obj({{"t","welcome"}, {"id",id}, {"token",token}, {"name",nm}, {"world",name}, {"mine", !ownerToken.empty() && ownerToken == token}, {"can", mayBuild(token)}, {"size", J::list({WW, WH})}}), tr = J::arr(), am = J::arr(), dr = J::arr(), pl = J::arr(), a = J::arr(), b = J::arr();
    if (!ownerToken.empty()) m.set("owner", ownerName); if (via >= 0) m.set("at", J::list({p.x, p.y}));
    J gs = J::arr(), ts = J::arr(), ss = J::arr(); for (auto& g : gates) gs.push(gateMsg(g.first)); for (auto& u : tunes) ts.push(tuneMsg(u.first)); for (auto& q : spins) ss.push(J::obj({{"key",q.first}, {"n",q.second.n}})); m.set("gates", gs); m.set("tunes", ts); m.set("spins", ss);
    for (int k : map) a.push(k); for (int k : bg) b.push(k); for (auto& t : trees) tr.push(treeMsg(t.first)); for (auto& q : atms) am.push(atmMsg(q.first)); for (auto& d : drops) dr.push(dropJ(d.second)); for (auto& q : players) if (!q.second.hidden) pl.push(pub(q.second)); m.set("hidden", p.hidden);
    m.set("map", a); m.set("bg", b); m.set("trees", tr); m.set("atms", am); m.set("drops", dr); m.set("players", pl); m.set("inv", bagJ(prof->inv)); m.set("gems", prof->gems); m.set("mod", prof->mod); m.set("lv", prof->lv); m.set("xp", prof->xp); m.set("need", xpNeed(prof->lv)); m.set("wear", wornJ(prof->worn));
    players.emplace(id, std::move(p)); env.send(id, m); dirty = true;
    for (auto& f : access) if (f.token == token) f.name = nm;
    if (!ownerToken.empty()) { if (ownerToken == token) ownerName = nm; tellFriends(); }
  }
  void leave(int id) { auto it = players.find(id); if (it == players.end()) return; endTrade(id, it->second.name+" left, trade cancelled"); asks.erase(id); std::erase_if(asks, [id](auto& a) { return a.second.to == id; }); auto& p = it->second; if (p.prof->blank()) profiles.erase(p.token); players.erase(it); cast(J::obj({{"t","leave"}, {"id",id}})); tellFriends(); }

  std::map<std::string, double> kicked;   // who may not come back in until when
  // after something outside this world changed a player
  void refresh(int id) { auto it = players.find(id); if (it == players.end()) return; wear(it->second); bag(it->second); }
  void rename(int id, const std::string& n) { auto it = players.find(id); if (it != players.end()) { it->second.name = n; cast(J::obj({{"t","nick"}, {"id",id}, {"name",n}})); } }
  // the others see a moderator leave and come back
  void hide(int id, bool on) { auto it = players.find(id); if (it == players.end() || it->second.hidden == on) return; Player& p = it->second; p.hidden = on; endTrade(id, "Trade cancelled"); const J m = on ? J::obj({{"t","leave"}, {"id",id}}) : J::obj({{"t","join"}, {"p",pub(p)}}); for (auto& q : players) if (q.first != id) env.send(q.first, m); tellFriends(); }
  int seenCount() const { int n = 0; for (auto& p : players) n += !p.second.hidden; return n; }
  bool mayBreak(const Player& p) const { return p.prof->mod || mayBuild(p.token); }
  void modded(int id) { auto it = players.find(id); if (it != players.end()) cast(J::obj({{"t","mod"}, {"id",id}, {"on",it->second.prof->mod}})); }

  void handle(int id, const J& m) {
    auto it = players.find(id); if (it == players.end()) return; Player& p = it->second; const std::string& t = m["t"].s; auto& inv = p.prof->inv; const double now = env.now();
    if (t == "p" && m["s"].a.size() == 9) {
      const auto& s = m["s"].a; for (int k : {0,1,2,3,7,8}) if (s[k].t != J::Num) return;
      double x = s[0].n, y = s[1].n; if (x < 0 || x > WW*T || y < -4000 || y > WH*T) return;
      const std::string& a = s[6].s; bool ok = a == "punch" || a == "wave" || a == "hurt" || a == "death";
      p.x = x; p.y = y; p.s = J::list({x, y, s[2].n, s[3].n, int(s[4].yes()), int(s[5].yes()), ok ? a : "", std::clamp(s[7].n, -90., 90.), s[8].n}); p.moved = true;
    } else if (t == "flag") { if (m["flag"].s == "az" || m["flag"].s == "tr") { p.flag = m["flag"].s; cast(J::obj({{"t","flag"}, {"id",id}, {"flag",p.flag}})); } }
    else if (t == "chat") {
      if (m["s"].t != J::Str || now < p.talk) return; std::string s = clean(m["s"].s, 90); if (s.empty()) return; if (p.prof->mute > now) return say(p, "You are muted for "+std::to_string(int((p.prof->mute-now)/60000)+1)+" more minutes");
      p.talk = now+700; cast(J::obj({{"t","chat"}, {"id",id}, {"name",p.name}, {"s",s}}));
    } else if (t == "buy") {
      const Offer* o = nullptr; for (auto& q : SHOP) if (m["id"].s == q.id) o = &q; if (!o) return;
      if (p.prof->gems < o->price) return say(p, std::to_string(o->price-p.prof->gems)+" more gems needed");
      std::map<int,int> got; const std::string why = deliver(*p.prof, *o, env, got); if (!why.empty()) return say(p, why); p.prof->gems -= o->price; wear(p); bag(p);
      if (got.count(o->rareItem)) say(p, std::string("VERY RARE! You got ")+item(o->rareItem)->name+"!"); env.send(id, J::obj({{"t","bought"}, {"got",bagJ(got)}}));
    } else if (t == "wear") {
      int k = m["item"].i(); if (!isItem(k) || !item(k) || !item(k)->wear || !inv.count(k)) return; auto& w = p.prof->worn; const char* slot = item(k)->wear;
      if (w.count(slot) && w[slot] == k) w.erase(slot); else w[slot] = k; wear(p);
    } else if (t == "fuse") {   // 100 World Locks are one Platinum Lock, both ways
      const int k = m["item"].i(); if (k != LOCK && k != PLATINUM) return; for (auto& q : trades) if (q.who[0] == id || q.who[1] == id) return say(p, "Finish the trade first");
      const int from = k == LOCK ? PLATINUM_WORTH : 1, to = k == LOCK ? PLATINUM : LOCK, n = k == LOCK ? 1 : PLATINUM_WORTH;
      if (count(p, k) < from) return say(p, "You need 100 World Locks to make a Platinum Lock"); if (count(p, to)+n > MAX) return say(p, "Your inventory is full");
      take(p, k, from); inv[to] += n; bag(p); env.send(id, J::obj({{"t","fused"}, {"item",to}, {"n",n}}));
    } else if (t == "trash" || t == "toss") {
      if (!m["item"].isInt() || !m["n"].isInt()) return; int k = m["item"].i(), n = m["n"].i(); if (!isItem(k) || n < 1 || count(p, k) < n) return;
      if (t == "toss") { bool right = p.s.a[4].yes(); int i = fdiv(p.x)+(right ? 1 : -1), j = fdiv(p.y-15); if (j < 0 || i < 0 || i >= WW || (solid(at(i, j)) && at(i, j) != FURNACE)) return say(p, "No room in front of you"); drop(i, j, k, n, i*T+16+(right ? 6 : -6)); }
      take(p, k, n); bag(p);
    } else if (t == "hit" || t == "use") {
      if (!m["i"].isInt() || !m["j"].isInt()) return; int i = m["i"].i(), j = m["j"].i(); if (i<0 || i>=WW || j<0 || j>=WH || now < p.cool) return;
      if (std::hypot(i*T+16-p.x, j*T+16-(p.y-15)) > T*3.4) return;
      p.cool = now+150;
      if (t == "hit" && at(i, j) == ROULETTE) { spin(p, j*WW+i); if (!mayBreak(p)) return; }
      if (!mayBreak(p)) { if (now > p.told) { p.told = now+1500; say(p, "This world is locked. Owner: "+ownerName); } return; }
      if (t == "hit") hit(p, i, j); else use(p, i, j, m["item"].isInt() ? m["item"].i() : 0);
    } else if (t == "look" || t == "gate" || t == "tune" || t == "cook" || t == "empty") fit(p, m);
    else if (t == "access") friends(p, m);
    else if (t == "trade") trade(p, m);
  }
  // Walking into a placed door. Returns where to go when that is another world, "WORLD" or "WORLD:id".
  std::string go(int id, const J& m) {
    auto it = players.find(id); if (it == players.end() || !m["i"].isInt() || !m["j"].isInt()) return ""; Player& p = it->second; const int i = m["i"].i(), j = m["j"].i(); if (i < 0 || i >= WW || j < 0 || j >= WH || map[j*WW+i] != ENTRANCE || env.now() < p.cool || std::hypot(i*T+16-p.x, j*T+16-(p.y-15)) > T*1.6) return "";
    p.cool = env.now()+500; const Gate g = gates[j*WW+i]; if (!g.open && !mayBuild(p.token)) { say(p, "This door is locked"); return ""; } if (g.to.empty()) { say(p, "This door does not lead anywhere yet"); return ""; }
    const size_t c = g.to.find(':'); const std::string w = c == std::string::npos ? "" : g.to.substr(0, c), d = c == std::string::npos ? g.to : g.to.substr(c+1);
    if (!w.empty() && w != name) return g.to; const int key = findGate(d, p.token); if (key >= 0 && key != j*WW+i) { p.x = key%WW*T+16; p.y = key/WW*T+T; env.send(id, J::obj({{"t","tp"}, {"x",p.x}, {"y",p.y}})); return ""; }
    if (w.empty()) say(p, "There is no door with the ID \""+d+"\" in this world"); else if (d.empty()) { p.x = SPAWN*T+16; p.y = GY*T; env.send(id, J::obj({{"t","tp"}, {"x",p.x}, {"y",p.y}})); } else say(p, "The destination door was not found"); return ""; }
  // call about 15 times a second
  void tick() {
    const double now = env.now(); J l = J::arr(); for (auto& [id, p] : players) if (p.moved) { if (!p.hidden) l.push(J::list({id, p.s})); p.moved = false; }
    if (!l.a.empty() && players.size() > 1) cast(J::obj({{"t","ps"}, {"l",l}}));
    for (auto& [key, q] : spins) if (q.end && q.end <= now) { q.end = 0; q.n = pick(37); auto by = players.find(q.by); const std::string nm = by == players.end() ? "Someone" : by->second.name; cast(J::obj({{"t","spun"}, {"key",key}, {"n",q.n}, {"s",nm+" spun the wheel: "+std::to_string(q.n)+(q.n ? redPocket(q.n) ? " red" : " black" : " green")}})); }
    for (auto& [id, p] : players) { bool got = false;
      for (auto it = drops.begin(); it != drops.end();) { Drop& d = it->second;
        if (at(fdiv(d.x), fdiv(d.y)) == FURNACE || now-d.born < 350 || std::fabs(d.x-p.x) > 20 || std::fabs(d.y-(p.y-12)) > 24) { ++it; continue; }
        if (d.item == GEM) p.prof->gems += d.n; else { if (count(p, d.item)+d.n > MAX) { ++it; continue; } p.prof->inv[d.item] += d.n; }
        cast(J::obj({{"t","take"}, {"d",d.id}, {"by",id}})); it = drops.erase(it); got = true; }
      if (got) bag(p); }
  }
  // control characters out, runs of blanks to one space, at most n letters
  static std::string clean(const std::string& s, int n) { std::string r; bool gap = false; for (size_t i = 0; i < s.size() && n > 0;) { unsigned c = ::next(s, i); if (c <= 32 || (c >= 127 && c <= 160) || c == 0xAD || c == 0x1680 || (c >= 0x2000 && c <= 0x200F) || (c >= 0x2028 && c <= 0x202F) || (c >= 0x205F && c <= 0x206F) || c == 0x3000 || c == 0xFEFF || (c >= 0xE000 && c <= 0xF8FF) || c == 0xFFFD) { gap = !r.empty(); continue; } if (gap) { r += ' '; gap = false; if (!--n) break; } utf8(r, c); n--; } return r; }

 private:
 public:
  static int packed(const J& v) { return v.t == J::Str ? int(v.s.size()) : v.t == J::Arr ? int(v.a.size()) : 0; }
 private:
  static bool unpack(const J& v, Map& out, int want = 0) { if (!want) want = WW*WH; if (packed(v) != want) return false; if (v.t == J::Str) { out.clear(); for (char c : v.s) out.push_back(c >= 'a' ? c-'a'+10 : c >= 'A' ? c-'A'+36 : c-'0'); } else { out.clear(); for (auto& c : v.a) out.push_back(c.i()); } for (auto& k : out) if (k && (k > SEED || !item(k))) k = 0; return true; }
  static std::string pack(const Map& m) { std::string s; for (int k : m) s += char(k < 10 ? '0'+k : k < 36 ? 'a'+k-10 : 'A'+k-36); return s; }
  static J dropJ(const Drop& d) { return J::obj({{"id",d.id}, {"x",d.x}, {"y",d.y}, {"item", d.item == GEM ? J("gem") : J(d.item)}, {"n",d.n}, {"from",d.from}, {"born",d.born}}); }
  static int count(const Player& p, int k) { auto it = p.prof->inv.find(k); return it == p.prof->inv.end() ? 0 : it->second; }
  static void take(Player& p, int k, int n) { if ((p.prof->inv[k] -= n) <= 0) p.prof->inv.erase(k); }
  bool mayBuild(const std::string& token) const { if (ownerToken.empty() || ownerToken == token) return true; for (auto& f : access) if (f.token == token) return true; return false; }
  // only names and list numbers go out, never tokens
  J ownerMsg(const Player& p) { J m = J::obj({{"t","owner"}}); if (ownerToken.empty()) return m; const bool mine = ownerToken == p.token; m.set("name", ownerName); m.set("mine", mine); m.set("can", mayBuild(p.token)); if (mine) m.set("list", friendsJ()); return m; }
  J friendsJ() { J l = J::arr(); for (auto& f : access) { int on = 0; for (auto& [id, q] : players) if (q.token == f.token && !q.hidden) on = id; l.push(J::obj({{"n",f.n}, {"name",f.name}, {"id",on}})); } return l; }
  void tellOwner() { for (auto& q : players) env.send(q.first, ownerMsg(q.second)); }
  void tellFriends() { if (!ownerToken.empty()) for (auto& q : players) if (q.second.token == ownerToken) env.send(q.first, ownerMsg(q.second)); }
  void friends(Player& p, const J& m) {
    if (ownerToken.empty() || ownerToken != p.token) return say(p, "Only the owner of the lock can do that");
    if (m["id"].isInt()) { auto it = players.find(m["id"].i()); if (it == players.end() || it->first == p.id) return; Player& q = it->second;
      if (mayBuild(q.token)) return say(p, q.name+" is already on the lock"); if (int(access.size()) >= FRIENDS) return say(p, "A lock can hold up to "+std::to_string(FRIENDS)+" people");
      access.push_back({nextFriend++, q.token, q.name}); say(p, q.name+" was added to the lock"); say(q, p.name+" added you to the lock, you can now build and break here");
    } else if (m["n"].isInt()) { auto f = std::find_if(access.begin(), access.end(), [&](auto& e) { return e.n == m["n"].i(); }); if (f == access.end()) return; const Friend gone = *f; access.erase(f); say(p, gone.name+" was removed from the lock"); for (auto& [id, q] : players) if (q.token == gone.token) say(q, p.name+" removed you from the lock");
    } else return;
    dirty = touched = true; tellOwner(); }
  Trade* tradeOf(int id) { for (auto& t : trades) if (t.who[0] == id || t.who[1] == id) return &t; return nullptr; }
  void showTrade(const Trade& t) { for (int s : {0, 1}) { auto side = [&](int k) { return J::obj({{"items",bagJ(t.items[k])}, {"ok",t.ok[k]}}); }; env.send(t.who[s], J::obj({{"t","trade"}, {"s",t.stage}, {"v",t.v}, {"id",t.who[1-s]}, {"name",players.at(t.who[1-s]).name}, {"me",side(s)}, {"you",side(1-s)}})); } }
  void endTrade(int id, const std::string& why) { for (size_t i = 0; i < trades.size(); i++) if (trades[i].who[0] == id || trades[i].who[1] == id) { const Trade t = trades[i]; trades.erase(trades.begin()+i); for (int w : t.who) { env.send(w, J::obj({{"t","trade"}, {"s",0}})); say(players.at(w), why); } return; } }
  void trade(Player& p, const J& m) {
    const std::string& a = m["a"].s; const double now = env.now(); Trade* t = tradeOf(p.id);
    if (a == "ask" || a == "no") { if (!m["id"].isInt()) return; auto it = players.find(m["id"].i()); if (it == players.end() || it->first == p.id) return; Player& q = it->second; auto back = asks.find(q.id); const bool asked = back != asks.end() && back->second.to == p.id && now-back->second.at < ASK_MS;
      if (a == "no") { if (asked) { asks.erase(back); say(q, p.name+" declined the trade"); } return; }
      if (t) return say(p, "You are already trading"); if (tradeOf(q.id)) return say(p, q.name+" is trading with someone else");
      if (asked) { asks.erase(back); asks.erase(p.id); Trade n; n.who[0] = q.id; n.who[1] = p.id; trades.push_back(n); return showTrade(trades.back()); }
      auto mine = asks.find(p.id); if (mine != asks.end() && now-mine->second.at < 3000) return say(p, "Wait a moment");
      asks[p.id] = {q.id, now}; say(p, "Trade request sent to "+q.name); return env.send(q.id, J::obj({{"t","trade"}, {"s","ask"}, {"id",p.id}, {"name",p.name}})); }
    if (!t) return; const int me = t->who[1] == p.id; auto& mine = t->items[me];
    if (a == "cancel") return endTrade(p.id, p.name+" cancelled the trade");
    if (a == "offer") { if (!m["n"].isInt()) return; const int n = m["n"].i(); const int k = m["item"].i(); if (!m["item"].isInt() || !isItem(k) || n < 0 || n > count(p, k)) return; auto had = mine.find(k); if (n == (had == mine.end() ? 0 : had->second)) return; if (!n) mine.erase(k); else { if (had == mine.end() && int(mine.size()) >= TRADE_SLOTS) return say(p, "You can offer up to "+std::to_string(TRADE_SLOTS)+" different items"); mine[k] = n; }
      t->stage = 1; t->v++; t->ok[0] = t->ok[1] = false; return showTrade(*t); }
    if (a == "back") { if (t->stage == 1 && !t->ok[me]) return; t->stage = 1; t->v++; t->ok[0] = t->ok[1] = false; return showTrade(*t); }
    if (a != "ok" || m["v"].i() != t->v) return;   // agreed to something that has changed since
    t->ok[me] = true; if (!t->ok[0] || !t->ok[1]) return showTrade(*t);
    if (t->stage == 1) { if (t->items[0].empty() && t->items[1].empty()) { t->ok[0] = t->ok[1] = false; t->v++; say(p, "Put something up for trade first"); return showTrade(*t); } t->stage = 2; t->v++; t->ok[0] = t->ok[1] = false; return showTrade(*t); }
    swap(*t); }
  // check both sides completely, then move everything at once
  void swap(const Trade& tr) {
    const Trade t = tr; Player* q[2] = {&players.at(t.who[0]), &players.at(t.who[1])};
    for (int s : {0, 1}) { Player &from = *q[s], &to = *q[1-s];
      for (auto [k, n] : t.items[s]) { if (count(from, k) < n) return endTrade(from.id, from.name+" does not have enough "+(isSeed(k) ? item(k-SEED)->name : item(k)->name)+", trade cancelled"); auto back = t.items[1-s].find(k); if (count(to, k)-(back == t.items[1-s].end() ? 0 : back->second)+n > MAX) return endTrade(from.id, to.name+" has no inventory space, trade cancelled"); } }
    for (int s : {0, 1}) for (auto [k, n] : t.items[s]) take(*q[s], k, n);
    for (int s : {0, 1}) for (auto [k, n] : t.items[s]) q[1-s]->prof->inv[k] += n;
    dirty = true; for (int s : {0, 1}) bag(*q[s]); endTrade(t.who[0], "Trade complete!"); }
  static std::string doorId(const std::string& s) { std::string o; for (char c : s) { if (c >= 'a' && c <= 'z') c -= 32; if ((c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9')) o += c; } return o.substr(0, 16); }
  static std::string target(const std::string& s) { const size_t c = s.find(':'); if (c == std::string::npos) return doorId(s); const std::string w = doorId(s.substr(0, c)), d = doorId(s.substr(c+1)); return w.empty() ? d : w+":"+d; }
  int findGate(const std::string& id, const std::string& token) const { if (!id.empty()) for (auto& [k, g] : gates) if (g.id == id && (g.open || mayBuild(token))) return k; return -1; }
 public:
  J gateMsg(int key) { auto g = gates.find(key); J m = J::obj({{"t","gate"}, {"key",key}}); if (g != gates.end()) { m.set("label", g->second.label); m.set("open", g->second.open); m.set("on", !g->second.to.empty()); } return m; }
  J tuneMsg(int key) { auto u = tunes.find(key); return J::obj({{"t","tune"}, {"key",key}, {"n",u == tunes.end() ? 0 : u->second.n}, {"ms",u == tunes.end() ? 0. : env.now()-u->second.at}}); }
 private:
  void spin(Player& p, int key) { Spin& q = spins[key]; if (q.end) return; q.end = env.now()+SPIN_MS; q.by = p.id; cast(J::obj({{"t","spin"}, {"key",key}})); }
  // settings of doors and music boxes; "look" asks for the current ones
  void fit(Player& p, const J& m) {
    if (!m["i"].isInt() || !m["j"].isInt()) return; const int i = m["i"].i(), j = m["j"].i(); if (i < 0 || i >= WW || j < 0 || j >= WH) return; const int key = j*WW+i, k = map[key]; if (k != ENTRANCE && k != MUSICBOX && k != FURNACE) return;
    if (!mayBuild(p.token)) return say(p, "Only people on the lock can change this");
    if (k == FURNACE) { const int need[] = {CRYSTAL, WINGS, LOVE}, want[] = {1, 1, FURNACE_LOVE}; int have[3] = {}; std::vector<int> in; for (auto& [n, d] : drops) if (fdiv(d.x) == i && fdiv(d.y) == j) { in.push_back(n); for (int q = 0; q < 3; q++) if (d.item == need[q]) have[q] += d.n; } auto gone = [&](int n) { drops.erase(n); cast(J::obj({{"t","take"}, {"d",n}})); };
      if (m["t"].s == "look") return env.send(p.id, J::obj({{"t","fit"}, {"key",key}, {"k",k}, {"have",J::list({have[0], have[1], have[2]})}}));
      if (m["t"].s == "empty") { for (int n : in) { const Drop d = drops[n]; if (d.item == GEM) p.prof->gems += d.n; else if (count(p, d.item)+d.n > MAX) { say(p, "Your inventory is full"); continue; } else p.prof->inv[d.item] += d.n; drops.erase(n); cast(J::obj({{"t","take"}, {"d",n}, {"by",p.id}})); } touched = true; return bag(p); }
      if (m["t"].s != "cook") return; for (int q = 0; q < 3; q++) if (have[q] < want[q]) return say(p, "The furnace needs "+std::to_string(want[q]-have[q])+" more "+item(need[q])->name);
      for (int q = 0; q < 3; q++) { int left = want[q]; for (int n : in) { auto d = drops.find(n); if (!left || d == drops.end() || d->second.item != need[q]) continue; const int u = std::min(left, d->second.n); left -= u; if (u == d->second.n) gone(n); else { d->second.n -= u; cast(J::obj({{"t","drop"}, {"d",dropJ(d->second)}})); } } }
      cast(J::obj({{"t","cook"}, {"key",key}, {"by",p.id}})); cast(J::obj({{"t","chat"}, {"id",p.id}, {"name",p.name}, {"s","SCIENCE!"}})); drop(fdiv(p.x), fdiv(p.y-15), GOLD_WINGS, 1, p.x); return learn(p, 100); }
    if (m["t"].s == "look") { J o = J::obj({{"t","fit"}, {"key",key}, {"k",k}}); if (k == ENTRANCE) { const Gate& g = gates[key]; o.set("label", g.label); o.set("id", g.id); o.set("to", g.to); o.set("open", g.open); } else o.set("n", tunes.count(key) ? tunes[key].n : 0); return env.send(p.id, o); }
    if (m["t"].s == "gate" && k == ENTRANCE) { gates[key] = {clean(m["label"].s, 24), doorId(m["id"].s), target(m["to"].s), m["open"].yes()}; cast(gateMsg(key)); }
    else if (m["t"].s == "tune" && k == MUSICBOX && m["n"].isInt()) { const int n = m["n"].i(); if (n < 0 || n > NTUNES) return; if (n) tunes[key] = {n, env.now()}; else tunes.erase(key); cast(tuneMsg(key)); }
    else return; dirty = touched = true; }
  int pick(int n) { return std::min(n-1, int(env.rand()*n)); }
  void cast(const J& m) { for (auto& p : players) env.send(p.first, m); }
  void say(const Player& p, const std::string& s) { env.send(p.id, J::obj({{"t","msg"}, {"s",s}})); }
  J treeMsg(int key) { auto it = trees.find(key); if (it == trees.end()) return J::obj({{"t","tree"}, {"key",key}, {"k",0}}); auto& t = it->second; return J::obj({{"t","tree"}, {"key",key}, {"k",t.k}, {"n",t.n}, {"mixed",t.mixed}, {"rem",std::max(0., t.end-env.now())}, {"total",item(t.k)->grow*1000}}); }
  J atmMsg(int key) { auto it = atms.find(key); if (it == atms.end()) return J::obj({{"t","atm"}, {"key",key}, {"rem",-1}}); return J::obj({{"t","atm"}, {"key",key}, {"rem",std::max(0., it->second-env.now())}}); }
  static J pub(const Player& p) { return J::obj({{"id",p.id}, {"name",p.name}, {"flag",p.flag}, {"s",p.s}, {"wear",wornJ(p.prof->worn)}, {"lv",p.prof->lv}, {"mod",p.prof->mod}}); }
  void wear(const Player& p) { dirty = true; cast(J::obj({{"t","wear"}, {"id",p.id}, {"wear",wornJ(p.prof->worn)}})); }
  void bag(Player& p) { auto& w = p.prof->worn; bool off = false; for (auto it = w.begin(); it != w.end();) if (!p.prof->inv.count(it->second)) { it = w.erase(it); off = true; } else ++it; if (off) wear(p); dirty = true; env.send(p.id, J::obj({{"t","inv"}, {"inv",bagJ(p.prof->inv)}, {"gems",p.prof->gems}, {"lv",p.prof->lv}, {"xp",p.prof->xp}, {"need",xpNeed(p.prof->lv)}})); }
  void learn(Player& p, int n) { auto& q = *p.prof; const int was = q.lv; q.xp += n; while (q.xp >= xpNeed(q.lv)) { q.xp -= xpNeed(q.lv); q.lv++; q.gems += q.lv*50; } dirty = true;
    if (q.lv > was) { cast(J::obj({{"t","lvl"}, {"id",p.id}, {"lv",q.lv}, {"n",q.lv*50}})); bag(p); } else env.send(p.id, J::obj({{"t","xp"}, {"xp",q.xp}})); }
  int rest(int i, int j) { while (j < WH-1 && at(i, j) != FURNACE && !solid(at(i, j+1)) && !isPlatform(at(i, j+1))) j++; return (j+1)*T-7; }
  void drop(int i, int j, int it, int n, double x = -1) {
    touched = true; Drop d{nextDrop++, it, n, x >= 0 ? x : i*T+16+std::round(env.rand()*18-9), double(rest(i, j)), j*T+16.0, env.now()}; drops[d.id] = d; cast(J::obj({{"t","drop"}, {"d",dropJ(d)}}));
    if (drops.size() > 500) { int old = drops.begin()->first; drops.erase(old); cast(J::obj({{"t","take"}, {"d",old}})); }
  }
  void resettle(int i) { for (auto& [id, d] : drops) if (fdiv(d.x) == i) { int j = fdiv(d.y); if (solid(at(i, j))) continue; double y = rest(i, j); if (y != d.y) { d.from = d.y; d.y = y; cast(J::obj({{"t","drop"}, {"d",dropJ(d)}})); } } }
  void gems(int i, int j, int max, double chance) { if (env.rand() < chance) drop(i, j, GEM, 1+pick(max)); }
  void hit(Player& p, int i, int j) {
    const int key = j*WW+i; const double now = env.now(); auto tr = trees.find(key); const bool tree = tr != trees.end(), wall = !tree && !map[key]; const int k = tree ? tr->second.k : map[key] ? map[key] : bg[key]; if (!k) return; const Item& I = *item(k);
    if (!tree && !I.grow && !I.lock && k != ATM && !isDecorBlock(k)) { if (k != BEDROCK) return; if (!p.prof->mod) return say(p, "Bedrock cannot be broken"); if (key == GY*WW+SPAWN) return say(p, "The block under the entrance has to stay"); }
    if (!tree && !wall && trees.count(key-WW)) return say(p, "Remove the tree on top first");
    if (!tree && !wall && I.lock && !ownerToken.empty() && ownerToken != p.token) return say(p, "Only the owner can remove the lock");
    if (tree && tr->second.end <= now) { int n = tr->second.n; trees.erase(tr); cast(J::obj({{"t","tree"}, {"key",key}, {"k",0}, {"by",p.id}, {"harvest",k}})); drop(i, j, k, n); if (env.rand() < .3) drop(i, j, SEED+k, 1); gems(i, j, I.gem+5, .9); dirty = true; return learn(p, 3+I.gem/20); }
    if (!tree && !wall && k == ATM && mayBuild(p.token)) {   // a moderator does not empty other people's machines
      auto atIt = atms.find(key); if (atIt == atms.end()) atIt = atms.emplace(key, now+ATM_CD).first;
      if (atIt->second <= now) { atIt->second = now+ATM_CD; dmg.erase(key); dirty = touched = true; cast(atmMsg(key)); drop(i, j, GEM, ATM_GEMS); say(p, "The ATM paid out 560 gems!"); return; }
    }
    auto old = dmg.find(key); auto hand = p.prof->worn.find("hand"); const int power = hand == p.prof->worn.end() ? 1 : hand->second == DIAMOND_SWORD ? 4 : hand->second == XMAS_PICKAXE ? 3 : hand->second == PICKAXE ? 2 : 1; const int n = (old != dmg.end() && now-old->second.at < 4000 ? old->second.n : 0)+power, hp = tree ? 4 : k == BEDROCK ? 8 : I.hp;
    if (n < hp) { dmg[key] = {n, now}; return cast(J::obj({{"t","dmg"}, {"key",key}, {"n",n}, {"hp",hp}, {"k",k}, {"by",p.id}})); }
    dmg.erase(key); dirty = touched = true;
    if (tree) { trees.erase(tr); cast(J::obj({{"t","tree"}, {"key",key}, {"k",0}, {"harvest",k}})); if (env.rand() < .5) drop(i, j, SEED+k, 1); return; }
    if (wall && isDecorBlock(k)) { bg[key] = 0; cast(J::obj({{"t","bg"}, {"key",key}, {"k",0}, {"was",k}, {"by",p.id}})); return drop(i, j, k, 1); }
    if (wall) { bg[key] = 0; cast(J::obj({{"t","bg"}, {"key",key}, {"k",0}, {"was",k}, {"by",p.id}})); if (env.rand() < .2) drop(i, j, SEED+k, 1); if (env.rand() < .2) drop(i, j, k, 1); gems(i, j, 3, .6); return learn(p, 1); }
    map[key] = 0; gates.erase(key); tunes.erase(key); spins.erase(key); cast(J::obj({{"t","tile"}, {"key",key}, {"k",0}, {"was",k}, {"by",p.id}})); resettle(i);
    if (k == BEDROCK) return;
    if (k == ATM) { atms.erase(key); cast(atmMsg(key)); return drop(i, j, k, 1); }
    if (k == LOVE) { const bool win = env.rand() < CRYSTAL_CHANCE; if (win) { drop(i, j, CRYSTAL, 1); say(p, "A Golden Love Crystal!"); } cast(J::obj({{"t","love"}, {"key",key}, {"win",win}})); return learn(p, 2); }
    if (k == XMAS_BLOCK) {
      learn(p, 2);
      if (env.rand() < .03) {
        drop(i, j, GEM, 50000);
        cast(J::obj({{"t","xmas"}, {"key",key}, {"win",true}, {"by",p.id}}));
        say(p, "YOU WIN! +50,000 gems!");
      } else {
        cast(J::obj({{"t","xmas"}, {"key",key}, {"win",false}, {"by",p.id}}));
        say(p, "No Prize");
      }
      return;
    }
    if (isDecorBlock(k)) return drop(i, j, k, 1);
    if (I.lock) { ownerToken.clear(); ownerName.clear(); access.clear(); tellOwner(); return drop(i, j, k, 1); }
    if (env.rand() < .27) drop(i, j, SEED+k, 1);
    if (env.rand() < .25) drop(i, j, k, 1);
    if (k == SUGARCANE || k == CHANDELIER) { if (env.rand() < .95) drop(i, j, GEM, std::max(1, I.gem/2)+pick(std::max(1, I.gem/2))); }
    else gems(i, j, I.gem, .85);
    learn(p, 1+I.gem/40);
  }
  void use(Player& p, int i, int j, int it) {
    if (!isItem(it) || !count(p, it) || it > GEAR) return; const int key = j*WW+i; const double now = env.now(); auto tr = trees.find(key); auto spend = [&] { take(p, it, 1); bag(p); };
    if (it > SEED) { const int k = it-SEED;
      if (tr != trees.end()) { Tree& t = tr->second;
        if (t.end <= now) return say(p, "This tree is fully grown, harvest it first"); if (t.mixed) return say(p, "This tree has already been spliced");
        const int r = mix(t.k, k); if (!r) return say(p, t.k == k ? "Splice it with a different seed" : "These two seeds do not splice");
        t = {r, now+item(r)->grow*1000., t.n, true}; say(p, std::string("Spliced: ")+item(r)->name+" Tree!");
      } else { if (map[key]) return; if (!solid(at(i, j+1))) return say(p, "Seeds are planted on top of a block"); trees[key] = {k, now+item(k)->grow*1000., 2+pick(4), false}; }
      touched = true; cast(treeMsg(key)); return spend(); }
    const Item& I = *item(it); if (map[key] || tr != trees.end() || (I.bg && bg[key])) return;
    if (I.lock && name == "START") return say(p, "START is open to everyone and cannot be locked. Create your own world!");
    if (I.lock && !ownerToken.empty()) return say(p, "This world already has a lock");
    if (I.bg) { bg[key] = it; touched = true; dmg.erase(key); cast(J::obj({{"t","bg"}, {"key",key}, {"k",it}})); return spend(); }
    if (solid(it)) for (auto& [id, q] : players) if (!q.hidden && i*T < q.x+9 && i*T+T > q.x-9 && j*T < q.y-.5 && j*T+T > q.y-29) return;
    map[key] = it; dmg.erase(key); touched = true; cast(J::obj({{"t","tile"}, {"key",key}, {"k",it}})); spend(); if (isPlatform(it)) resettle(i); if (it == ENTRANCE) gates[key] = {};
    if (it == ATM) { atms[key] = now+ATM_CD; cast(atmMsg(key)); }
    if (I.lock) { ownerToken = p.token; ownerName = p.name; access.clear(); tellOwner(); }
  }
};

// does this save still hold 100 x 40 worlds? They grow when loaded, so whoever loads it keeps a copy of the file first
inline bool oldWorlds(const J& save) { const int n = OLD_W*OLD_H; if (World::packed(save["map"]) == n) return true; for (auto& [k, w] : save["worlds"].o) if (World::packed(w["map"]) == n) return true; return false; }

// Everything outside a single world: who is connected, which worlds exist, shared profiles.
class Hub {
 public:
  struct Conn { std::string token, name, flag; World* world = nullptr; std::string real = ""; double since = 0; bool hidden = false; };   // real = name before the admin fixed one
  Env env; Profiles profiles; std::map<std::string, std::unique_ptr<World>> worlds; std::map<int, Conn> conns; bool changed = false; int adGems = 0; std::map<std::string, double> paid; struct Order { std::string token; int gems, cents; bool done; double at; }; std::map<std::string, Order> orders; std::vector<J> log;   // log = what the admin did, newest first   // adGems > 0: watching a video pays; paid = transactions already counted
  Hub(Env e, const J& save = J()) : env(std::move(e)) {
    for (auto& [t, v] : save["profiles"].o) { auto p = std::make_shared<Profile>(); p->gems = v["gems"].i(); p->seen = v["seen"].num(); p->lv = std::clamp(v["lv"].i(1), 1, 1000); p->xp = std::max(0, v["xp"].i()); p->name = v["name"].s; p->made = v["made"].num(); if (p->made <= 0) p->made = p->seen; p->played = v["played"].num(); p->nick = World::clean(v["nick"].s, 20); p->mod = v["mod"].yes(); p->mute = v["mute"].num(); for (auto& [k, n] : v["inv"].o) { int id = atoi(k.c_str()); if (isItem(id) && n.i() > 0) p->inv[id] = std::min(MAX, n.i()); } for (auto& [k, n] : v["worn"].o) if (n.i() > GEAR && isItem(n.i()) && k == item(n.i())->wear) p->worn[k] = n.i(); profiles[t] = p; }
    for (auto& [t, v] : save["paid"].o) paid[t] = v.num(); for (auto& [t, v] : save["orders"].o) orders[t] = {v["who"].s, v["gems"].i(), v["cents"].i(), v["done"].yes(), v["at"].num()}; for (auto& q : save["log"].a) log.push_back(q);
    if (save["worlds"]) for (auto& [n, w] : save["worlds"].o) worlds[n] = std::make_unique<World>(env, profiles, n, w); else if (save["map"]) worlds["START"] = std::make_unique<World>(env, profiles, "START", save);
  }
  Hub(const Hub&) = delete;
  bool dirty() const { if (changed) return true; for (auto& w : worlds) if (w.second->dirty) return true; return false; }
  void saved() { changed = false; for (auto& w : worlds) w.second->dirty = false; }
  J save() const { J p = J::obj(), w = J::obj(); for (auto& [t, v] : profiles) p.o.push_back({t, J::obj({{"inv",bagJ(v->inv)}, {"gems",v->gems}, {"seen",v->seen}, {"worn",wornJ(v->worn)}, {"lv",v->lv}, {"xp",v->xp}, {"made",v->made}, {"played",playedOf(t)}, {"name",v->name}, {"nick",v->nick}, {"mod",v->mod}, {"mute",v->mute}})}); for (auto& [n, v] : worlds) if (v->touched) w.o.push_back({n, v->save()}); J d = J::obj(); for (auto& [t, v] : paid) d.o.push_back({t, v}); J r = J::obj(); for (auto& [t, v] : orders) r.o.push_back({t, J::obj({{"who",v.token}, {"gems",v.gems}, {"cents",v.cents}, {"done",v.done}, {"at",v.at}})}); return J::obj({{"profiles",p}, {"worlds",w}, {"paid",d}, {"orders",r}, {"log",[&] { J l = J::arr(); for (auto& q : log) l.push(q); return l; }()}}); }
  // the name the ad network knows a player by; the token itself must never leave the game
  static std::string adId(const std::string& token) { return sha::hex(sha::raw("ad:"+token)).substr(0, 32); }
  bool reward(const std::string& id, const std::string& tx) {
    if (adGems <= 0 || tx.empty() || tx.size() > 128 || paid.count(tx)) return false;
    for (auto& [t, p] : profiles) if (adId(t) == id) { const double now = env.now(); std::erase_if(paid, [&](auto& q) { return now-q.second > 30*864e5; }); paid[tx] = now; p->gems += adGems; changed = true;
      for (auto& [n, c] : conns) if (c.token == t) env.send(n, J::obj({{"t","adpaid"}, {"n",adGems}, {"gems",p->gems}})); return true; }
    return false; }
  void leave(int id) { out(id); auto it = conns.find(id); if (it == conns.end()) return; if (auto p = profiles.find(it->second.token); p != profiles.end()) { p->second->played = playedOf(it->second.token); changed = true; } conns.erase(it); }
  double playedOf(const std::string& token) const { auto p = profiles.find(token); double n = p == profiles.end() ? 0 : p->second->played; for (auto& c : conns) if (c.second.token == token) n += std::max(0., env.now()-c.second.since); return n; }
  void tick() { for (auto& w : worlds) if (!w.second->players.empty()) w.second->tick(); }
  static bool isSteam(const std::string& token) { return token.rfind("steam-", 0) == 0; }
  // steam = account number that Steam itself has confirmed; then the profile belongs to that account and carries its name
  void hello(int id, const J& m, const std::string& steam = "", const std::string& nick = "") {
    if (conns.count(id)) return; std::string token = m["token"].s; if (isSteam(token)) token.clear();   // nobody gets into an account by naming it
    if (!steam.empty()) { const std::string old = token; token = "steam-"+steam; for (auto& c : conns) if (c.second.token == token) { const int gone = c.first; env.send(gone, J::obj({{"t","msg"}, {"s","You signed in somewhere else"}})); leave(gone); break; }
      // what was earned as a guest on this machine moves into the account the first time
      auto g = goodToken(old) ? profiles.find(old) : profiles.end(); if (g != profiles.end() && !profiles.count(token) && std::none_of(conns.begin(), conns.end(), [&](auto& c) { return c.second.token == old; })) { profiles[token] = g->second; profiles.erase(old); for (auto& [n, w] : worlds) { if (w->ownerToken == old) { w->ownerToken = token; w->touched = true; } for (auto& f : w->access) if (f.token == old) f.token = token; } changed = true; } }
    // the same game coming back (dropped line, or restarted for an update) replaces its old connection
    else if (m["back"].yes() && goodToken(token)) for (auto& c : conns) if (c.second.token == token) { const int gone = c.first; leave(gone); break; }
    std::set<std::string> names; bool taken = false; for (auto& c : conns) { names.insert(c.second.name); taken |= c.second.token == token; }
    if (taken || !goodToken(token)) token = newToken(); std::string base = steam.empty() ? "Guest" : World::clean(nick, 20); if (base.empty()) base = "Player"; auto own = profiles.find(token); if (own != profiles.end() && !own->second->nick.empty()) base = own->second->nick; std::string name = base; for (int n = 2; names.count(name); n++) name = base+std::to_string(n);
    std::string real = steam.empty() ? "Guest" : World::clean(nick, 20); if (real.empty()) real = "Player"; conns[id] = {token, name, m["flag"].s, nullptr, real, env.now()}; J o = J::obj({{"t","hello"}, {"token",steam.empty() ? token : ""}, {"name",name}, {"steam",!steam.empty()}}); auto p = profiles.find(token); const Profile q = p == profiles.end() ? Profile() : *p->second; o.set("mod", q.mod); o.set("lv", q.lv); o.set("xp", q.xp); o.set("need", xpNeed(q.lv)); o.set("gems", q.gems);
    env.send(id, o); env.send(id, catalogJ()); if (adGems > 0) env.send(id, J::obj({{"t","ad"}, {"id",adId(token)}, {"n",adGems}})); return lobby(id); }
  // Gem packs paid through Steam. An order is written down before Steam hears of it and pays out once.
  std::string order(int id, const Pack& k) { auto c = conns.find(id); if (c == conns.end() || !isSteam(c->second.token)) return ""; const double now = env.now(); std::erase_if(orders, [&](auto& o) { return !o.second.done && now-o.second.at > 7*864e5; }); int open = 0; for (auto& o : orders) open += !o.second.done && o.second.token == c->second.token && now-o.second.at < 36e5; if (open >= 5) return "";
    static std::random_device rd; std::string n; do n = std::to_string((uint64_t(rd() & 0x7fffffff)<<32 | rd()) | 1); while (orders.count(n)); orders[n] = {c->second.token, k.gems, k.cents, false, now}; changed = true; return n; }
  bool payOrder(const std::string& n) { auto o = orders.find(n); if (o == orders.end() || o->second.done) return false; o->second.done = changed = true; auto& p = profiles[o->second.token]; if (!p) p = std::make_shared<Profile>(); p->gems += o->second.gems; for (auto& [id, c] : conns) if (c.token == o->second.token) env.send(id, J::obj({{"t","packpaid"}, {"n",o->second.gems}, {"gems",p->gems}})); return true; }
  void dropOrder(const std::string& n) { auto o = orders.find(n); if (o != orders.end() && !o->second.done) { orders.erase(o); changed = true; } }
  void handle(int id, const J& m) {
    const std::string& t = m["t"].s; auto it = conns.find(id);
    if (t == "hi") return hello(id, m);
    if (it == conns.end()) return; Conn& c = it->second;
    if (t == "enter") return enter(id, m["w"].s, "");
    if (t == "go") { if (!c.world) return; const std::string to = c.world->go(id, m); if (to.empty()) return; const size_t q = to.find(':'); return enter(id, to.substr(0, q), to.substr(q+1)); }
    if (t == "exit" || t == "lobby") { if (t == "exit") out(id); return lobby(id); }
    if (t == "me") { auto p = profiles.find(c.token); return env.send(id, J::obj({{"t","me"}, {"played",playedOf(c.token)}, {"age",p == profiles.end() ? 0. : env.now()-p->second->made}, {"mute",p == profiles.end() ? 0. : std::max(0., p->second->mute-env.now())}})); }
    if (t == "mod") return police(id, m);
    if (t == "flag") c.flag = m["flag"].s;
    if (c.world) c.world->handle(id, m);
  }
 private:
  static std::string low(std::string s) { for (char& c : s) if (c >= 'A' && c <= 'Z') c += 32; return s; }
  static std::string keyOf(const std::string& token) { return sha::hex(sha::raw("admin:"+token)).substr(0, 24); }
  std::string tokenOf(const std::string& key) const { if (key.size() == 24) { for (auto& [t, p] : profiles) if (keyOf(t) == key) return t; for (auto& [n, c] : conns) if (keyOf(c.token) == key) return c.token; } return ""; }
  Profile& profileOf(const std::string& token) { auto& p = profiles[token]; if (!p) p = std::make_shared<Profile>(); return *p; }
  int connOf(const std::string& token) const { for (auto& [n, c] : conns) if (c.token == token) return n; return 0; }
  std::string nameOf(const std::string& token) const { if (const int n = connOf(token)) return conns.at(n).name; auto p = profiles.find(token); return p == profiles.end() || (p->second->nick.empty() && p->second->name.empty()) ? "Guest" : p->second->nick.empty() ? p->second->name : p->second->nick; }
  void note(const std::string& s) { log.insert(log.begin(), J::obj({{"at",env.now()}, {"s",s}})); if (log.size() > 200) log.resize(200); changed = true; }
  // shows a player at once what the admin changed
  void show(const std::string& token) { changed = true; const int id = connOf(token); if (!id) return; Conn& c = conns.at(id); const Profile& p = profileOf(token); if (c.world) c.world->refresh(id); else env.send(id, J::obj({{"t","inv"}, {"inv",bagJ(p.inv)}, {"gems",p.gems}, {"lv",p.lv}, {"xp",p.xp}, {"need",xpNeed(p.lv)}})); }
  J rowOf(const std::string& token) const { auto it = profiles.find(token); const Profile p = it == profiles.end() ? Profile() : *it->second; const int id = connOf(token); return J::obj({{"key",keyOf(token)}, {"name",nameOf(token)}, {"on",id != 0}, {"world",id && conns.at(id).world ? conns.at(id).world->name : ""}, {"lv",p.lv}, {"xp",p.xp}, {"need",xpNeed(p.lv)}, {"gems",p.gems}, {"seen",p.seen}, {"mod",p.mod}, {"steam",isSteam(token) ? token.substr(6) : ""}}); }
  // /kick and /mute, only inside the moderator's own world and never against another moderator
  void police(int id, const J& m) {
    Conn& c = conns.at(id); auto me = profiles.find(c.token); if (!c.world || me == profiles.end() || !me->second->mod) return; auto say = [&](int n, const std::string& s) { env.send(n, J::obj({{"t","msg"}, {"s",s}})); }; const std::string who = low(m["name"].s), &a = m["a"].s; int to = 0;
    if (a == "invis") { c.hidden = m["on"].yes(); c.world->hide(id, c.hidden); return env.send(id, J::obj({{"t","invis"}, {"on",c.hidden}})); }
    for (auto& [n, q] : c.world->players) if (low(q.name) == who) to = n;
    if (!to) return say(id, "Nobody here has that name"); Conn& o = conns.at(to); Profile& p = profileOf(o.token); if (to == id || p.mod) return say(id, "You cannot do that to a moderator");
    if (a == "kick") { const std::string w = c.world->name, n = o.name; c.world->kicked[o.token] = env.now()+6e5; env.send(to, J::obj({{"t","kicked"}})); out(to); lobby(to); say(to, "A moderator removed you from this world"); say(id, n+" was kicked for 10 minutes"); note("Moderatör "+c.name+", "+n+" oyuncusunu "+w+" dünyasından attı"); }
    else if (a == "mute") { const int k = std::clamp(m["min"].i(10), 1, 1440); p.mute = env.now()+k*6e4; say(to, "A moderator muted you for "+std::to_string(k)+" minutes"); say(id, o.name+" was muted for "+std::to_string(k)+" minutes"); note("Moderatör "+c.name+", "+o.name+" oyuncusunu "+std::to_string(k)+" dakika susturdu"); }
    else if (a == "unmute") { p.mute = 0; changed = true; say(to, "You can chat again"); say(id, o.name+" can chat again"); } }
 public:
  // ---- the admin panel; every change returns why it was refused, or nothing ----
  J adminMeta() const { J i = J::arr(), k = J::arr(); for (auto& q : ITEMS) { if (isItem(q.id)) i.push(J::obj({{"id",q.id}, {"name",q.name}, {"wear",q.wear != nullptr}})); if (isItem(SEED+q.id) && q.id < SEED) i.push(J::obj({{"id",SEED+q.id}, {"name",std::string(q.name)+" Seed"}, {"wear",false}})); } std::sort(i.a.begin(), i.a.end(), [](const J& a, const J& b) { return a["name"].s < b["name"].s; });
    for (auto& q : PACKS) k.push(J::obj({{"id",q.id}, {"name",std::string(q.name)+": "+std::to_string(q.gems)+" gem"}})); for (auto& q : SHOP) k.push(J::obj({{"id",q.id}, {"name",q.item ? std::to_string(q.count)+"x "+item(q.item)->name : std::to_string(q.seeds)+"x Seed Pack"}})); return J::obj({{"items",i}, {"packs",k}}); }
  J adminList(const std::string& q, const std::string& filter) const {
    std::set<std::string> all; for (auto& p : profiles) all.insert(p.first); std::map<std::string, const World*> live; for (auto& c : conns) { all.insert(c.second.token); live[c.second.token] = c.second.world; } struct Row { const std::string* t; bool on; double seen; }; std::vector<Row> l; const std::string want = low(q);
    for (auto& t : all) { auto o = live.find(t); auto p = profiles.find(t); const bool on = o != live.end(); if ((filter == "on" && !on) || (filter == "mod" && (p == profiles.end() || !p->second->mod))) continue; if (!want.empty() && low(nameOf(t)).find(want) == std::string::npos && !(on && o->second && low(o->second->name).find(want) != std::string::npos) && !(isSteam(t) && t.substr(6) == q)) continue; l.push_back({&t, on, p == profiles.end() ? 0 : p->second->seen}); }
    std::stable_sort(l.begin(), l.end(), [](const Row& a, const Row& b) { return a.on != b.on ? a.on : a.seen > b.seen; }); J a = J::arr(), g = J::arr(); for (auto& r : l) { if (a.a.size() >= 200) break; a.push(rowOf(*r.t)); } for (size_t i = 0; i < log.size() && i < 30; i++) g.push(log[i]);
    return J::obj({{"list",a}, {"found",int(l.size())}, {"total",int(all.size())}, {"online",int(conns.size())}, {"log",g}}); }
  J adminPlayer(const std::string& key) const { const std::string t = tokenOf(key); if (t.empty()) return J(); J o = rowOf(t), w = J::arr(), r = J::arr(); auto it = profiles.find(t); const Profile p = it == profiles.end() ? Profile() : *it->second; for (auto& [n, q] : worlds) if (q->ownerToken == t) w.push(n); for (auto& [n, q] : orders) if (q.done && q.token == t) r.push(J::obj({{"gems",q.gems}, {"cents",q.cents}, {"at",q.at}}));
    o.set("nick", p.nick); o.set("mute", std::max(0, int(std::ceil((p.mute-env.now())/6e4)))); o.set("inv", bagJ(p.inv)); o.set("worn", wornJ(p.worn)); o.set("worlds", w); o.set("orders", r); return o; }
  std::string adminEdit(const std::string& key, const J& s) {
    const std::string t = tokenOf(key); if (t.empty()) return "Oyuncu bulunamadı"; if (s.t != J::Obj) return "Geçersiz istek"; Profile q = profileOf(t); const std::string was = nameOf(t); std::string what; auto said = [&](const std::string& w) { what += (what.empty() ? "" : ", ")+w; };
    auto whole = [&](const char* k, int lo, int hi, int& out) { const J& v = s[k]; if (v.t == J::Nul) return true; if (!v.isInt() || v.i() < lo || v.i() > hi) return false; out = v.i(); said(std::string(k)+" "+std::to_string(out)); return true; }; int mute = -1;
    if (!whole("lv", 1, 1000, q.lv)) return "Seviye 1 ile 1000 arasında olmalı"; if (!whole("xp", 0, 2000000000, q.xp)) return "XP geçersiz"; if (q.xp >= xpNeed(q.lv)) return "Bu seviyede XP en fazla "+std::to_string(xpNeed(q.lv)-1)+" olabilir"; if (!whole("gems", 0, 2000000000, q.gems)) return "Gem 0 ile 2 milyar arasında olmalı"; if (!whole("mute", 0, 525600, mute)) return "Susturma süresi geçersiz"; if (mute >= 0) q.mute = mute ? env.now()+mute*6e4 : 0;
    if (s["nick"].t != J::Nul) { if (s["nick"].t != J::Str) return "İsim geçersiz"; q.nick = World::clean(s["nick"].s, 20); for (auto& [n, p] : profiles) if (n != t && !q.nick.empty() && low(p->nick) == low(q.nick)) return "Bu isim başka bir oyuncuya sabitlenmiş"; said("isim "+(q.nick.empty() ? std::string("serbest") : q.nick)); }
    if (s["mod"].t != J::Nul) { if (s["mod"].t != J::Bool) return "Geçersiz istek"; q.mod = s["mod"].yes(); said(q.mod ? "moderatör yapıldı" : "moderatörlük alındı"); }
    for (auto& [k, v] : s["inv"].o) { const int id = atoi(k.c_str()); if (!isItem(id) || !v.isInt() || v.i() < 0 || v.i() > MAX) return "Eşya adedi 0 ile 200 arasında olmalı"; if (v.i()) q.inv[id] = v.i(); else q.inv.erase(id); said(std::string(item(isSeed(id) ? id-SEED : id)->name)+(isSeed(id) ? " Seed " : " ")+std::to_string(v.i())); }
    for (auto& [k, v] : s["worn"].o) { const int id = atoi(k.c_str()); if (id <= GEAR || !isItem(id)) return "Bu eşya giyilemez"; const char* w = item(id)->wear; if (v.yes()) q.worn[w] = id; else if (auto o = q.worn.find(w); o != q.worn.end() && o->second == id) q.worn.erase(o); said(std::string(item(id)->name)+(v.yes() ? " giydirildi" : " çıkarıldı")); }
    std::erase_if(q.worn, [&](auto& w) { return !q.inv.count(w.second); }); if (what.empty()) return "Değişen bir şey yok"; Profile& p = profileOf(t); const bool mod = p.mod != q.mod, name = p.nick != q.nick; p = q; note(was+": "+what);
    if (const int id = connOf(t)) { Conn& c = conns.at(id); if (name) { std::set<std::string> used; for (auto& [n, o] : conns) if (n != id) used.insert(o.name); const std::string base = !q.nick.empty() ? q.nick : isSteam(t) ? c.real : "Guest"; std::string n = base; for (int k = 2; used.count(n); k++) n = base+std::to_string(k); c.name = n; if (c.world) c.world->rename(id, n); else env.send(id, J::obj({{"t","nick"}, {"id",0}, {"name",n}})); } if (mod) { if (!q.mod && c.hidden) { c.hidden = false; if (c.world) c.world->hide(id, false); env.send(id, J::obj({{"t","invis"}, {"on",false}})); } if (c.world) c.world->modded(id); env.send(id, J::obj({{"t","msg"}, {"s",q.mod ? "You are now a moderator" : "You are no longer a moderator"}})); } }
    show(t); return ""; }
  std::string adminGems(const std::string& key, const J& n) { const std::string t = tokenOf(key); if (t.empty()) return "Oyuncu bulunamadı"; if (!n.isInt() || n.i() < 1 || n.i() > 100000000) return "Miktar 1 ile 100 milyon arasında olmalı"; Profile& p = profileOf(t); if (p.gems > 2000000000-n.i()) return "Oyuncunun gem sınırı aşılıyor"; p.gems += n.i(); note(nameOf(t)+": "+std::to_string(n.i())+" gem yollandı"); show(t); if (const int id = connOf(t)) env.send(id, J::obj({{"t","gift"}, {"n",n.i()}, {"gems",p.gems}})); return ""; }
  // arrives exactly like a purchase, without taking gems or money
  std::string adminPack(const std::string& key, const std::string& pack) {
    const std::string t = tokenOf(key); if (t.empty()) return "Oyuncu bulunamadı"; Profile& p = profileOf(t); const int id = connOf(t);
    for (auto& k : PACKS) if (pack == k.id) { if (p.gems > 2000000000-k.gems) return "Oyuncunun gem sınırı aşılıyor"; p.gems += k.gems; note(nameOf(t)+": "+k.name+" paketi verildi"); show(t); if (id) env.send(id, J::obj({{"t","packpaid"}, {"n",k.gems}, {"gems",p.gems}})); return ""; }
    for (auto& k : SHOP) if (pack == k.id) { std::map<int,int> got; if (!deliver(p, k, env, got).empty()) return k.item && item(k.item)->wear ? "Oyuncuda bu eşya zaten var" : "Oyuncunun envanterinde yer yok"; note(nameOf(t)+": "+(k.item ? std::to_string(k.count)+"x "+item(k.item)->name : "Seed Pack")+" paketi verildi"); show(t); if (id) env.send(id, J::obj({{"t","bought"}, {"got",bagJ(got)}})); return ""; }
    return "Paket bulunamadı"; }
 private:
  void enter(int id, std::string n, const std::string& door) { Conn& c = conns.at(id); bool ok = !n.empty() && n.size() <= 16; for (char& q : n) { if (q >= 'a' && q <= 'z') q -= 32; if (!((q >= 'A' && q <= 'Z') || (q >= '0' && q <= '9'))) ok = false; }
      if (!ok) return env.send(id, J::obj({{"t","msg"}, {"s","World names can only use letters and numbers"}}));
      if (!worlds.count(n) && worlds.size() >= 200) return env.send(id, J::obj({{"t","msg"}, {"s","The server has no room for a new world"}}));
      if (auto k = worlds.find(n); k != worlds.end()) if (auto q = k->second->kicked.find(c.token); q != k->second->kicked.end()) { if (q->second > env.now()) { out(id); env.send(id, J::obj({{"t","kicked"}})); lobby(id); return env.send(id, J::obj({{"t","msg"}, {"s","A moderator removed you from this world, try again later"}})); } k->second->kicked.erase(q); }
      out(id); auto& w = worlds[n]; if (!w) w = std::make_unique<World>(env, profiles, n); c.world = w.get(); return w->join(id, c.token, c.flag, c.name, door, c.hidden); }
  void out(int id) { auto it = conns.find(id); if (it == conns.end() || !it->second.world) return; World* w = it->second.world; it->second.world = nullptr; w->leave(id); changed |= w->dirty; if (w->players.empty() && !w->touched) worlds.erase(w->name); }
  void lobby(int id) { std::vector<World*> l; for (auto& w : worlds) if (w.second->seenCount() || w.first == "START") l.push_back(w.second.get()); std::stable_sort(l.begin(), l.end(), [](World* a, World* b) { return a->seenCount() > b->seenCount(); });
    const std::string me = conns.count(id) ? conns.at(id).token : ""; J a = J::arr(); bool start = false; for (auto* w : l) { if (a.a.size() >= 12) break; J e = J::obj({{"n",w->name}, {"c",w->seenCount()}}); if (w->ownerToken == me) e.set("m", true); if (!w->ownerToken.empty()) e.set("o", w->ownerName); a.push(e); start |= w->name == "START"; } if (!start) a.push(J::obj({{"n","START"}, {"c",0}})); int more = 0; for (auto& [n, w] : worlds) if (more < 8 && !me.empty() && w->ownerToken == me && std::find(l.begin(), l.end(), w.get()) == l.end()) { a.push(J::obj({{"n",n}, {"c",0}, {"o",w->ownerName}, {"m",true}})); more++; }
    env.send(id, J::obj({{"t","lobby"}, {"l",a}})); }
};
}
