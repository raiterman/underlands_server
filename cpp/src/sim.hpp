// World rules. The server runs this for everyone; the game runs the same code when playing offline.
// Messages and the save file match the browser version, so both can share a server and a world.
#pragma once
#include "json.hpp"
#include "sha256.hpp"
#include <bitset>
#include <algorithm>
#include <array>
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
constexpr int T = 32, DOOR = 13, BEDROCK = 4, LAVA = 18, LOCK = 20, ATM = 21, XMAS_BLOCK = 22, EMERALD_BLK = 23, SAPPHIRE_BLK = 24, NEON_BLK = 25, ROYAL_BLK = 26, CANDY_BLK = 27, SUGARCANE = 28, CHANDELIER = 29, PLATFORM = 30, GOLD_PLATFORM = 31, BANK_PLATFORM = 32, VELVET = 33, VAULT = 34, ENTRANCE = 35, ROULETTE = 36, MUSICBOX = 37, PLATINUM = 38, LOVE = 39, FURNACE = 40, CRYSTAL = 41, WATER = 42, FISH = 43, WORLD_CLEARER = 49, DOOR_MOVER = 50, DIAMOND_FLASH = 807, BLOCK = 300, GLASS = 14, LAMP = 16, CAVE = 17, SEED = 100, GEAR = 200, MAX = 200, GEM = -1;
constexpr int CLOUD_RING = 808, GEMINI_RING = 809, WIND_RING = 810, FORTUNE_RING = 811, FORCE_RING = 812;   // won from the Ringmaster in CARNIVAL, never sold
inline bool isSpecialTool(int k) { return k == WORLD_CLEARER || k == DOOR_MOVER; }
constexpr int PICKAXE = 201, CROWN = 202, WINGS = 203, XMAS_PICKAXE = 210, GOLD_ARMOR = 215, DIAMOND_SWORD = 218, GOLD_WINGS = 219, DEVIL_WINGS = 220, DOG = 221, CAT = 222, DRAGON = 223, PENGUIN = 224, SLIME = 225, ROD = 226, NEVER = 1<<30, ATM_GEMS = 560;
constexpr double ATM_CD = 86400000.0, SPIN_MS = 3200, CRYSTAL_CHANCE = .15; constexpr int PLATINUM_WORTH = 100, FURNACE_LOVE = 200;
inline const char* const TUNES[] = {"Morning Walk","Crystal Cave","Casino Night","Forest Dance","Moonlight","Pirate Song"};
constexpr int NTUNES = 6, ROUNDS = 20000;   // ROUNDS = how slow the password hash is
inline bool redPocket(int n) { static const std::set<int> R{1,3,5,7,9,12,14,16,18,19,21,23,25,27,30,32,34,36}; return R.count(n); }

// hp = punches, grow = seconds, gem = most gems one break can give, c = [main, dark, light]
struct Item { int id; const char* name; const char* img; int hp, grow, gem; unsigned c[3]; const char* info = ""; bool bg = false, lock = false; const char* wear = nullptr; int rare = 0; };
#include "luxury_data.hpp"
inline const Item ITEMS[] = {
  {1,"Dirt","dirt",3,120,6,{0xad6020,0x8c401c,0xc88830}}, {2,"Rock","stone",5,200,10,{0x747c87,0x5c646f,0xa4acb4}}, {3,"Wood","wood",4,480,18,{0xbd8240,0x5a3413,0xdba45c}},
  {4,"Bedrock","bedrock",NEVER,0,0,{}}, {5,"Sand","sand",2,280,10,{0xe2be6c,0xb08440,0xf6dc94}}, {6,"Brick","brick",5,600,24,{0xb8463a,0x8a2c24,0xcdb8a4}},
  {7,"Log","log",4,360,14,{0x6f4524,0x472a14,0x8e5c32}}, {8,"Leaf","leaves",2,400,12,{0x2c8a1c,0x0c4a12,0x7fdc34}}, {9,"Ice","ice",3,960,35,{0xa0dcf4,0x5aa4cc,0xeafcff}},
  {10,"Snow","snow",2,720,25,{0xeaf0fa,0xa0b4d0,0xffffff}}, {11,"Gold Ore","gold",6,1920,80,{0xf4c020,0xb0740c,0xfff08c}}, {12,"Ruby Ore","ruby",7,3360,160,{0xe02c4c,0x8c1030,0xff9cac}},
  {13,"Door","door",NEVER,0,0,{}}, {14,"Glass","glass",2,1200,40,{0xa8dcec,0x5c9cb4,0xf0fcff}}, {15,"Marble","marble",5,1440,50,{0xe4e0dc,0xa49c9c,0xffffff}},
  {16,"Lantern","lantern",3,2400,110,{0xffc040,0x5a3413,0xfff4b0}}, {17,"Cave Wall","cave",3,240,5,{0x4a2a1c,0x2c1810,0x6a4030},"A wall that fills the space behind blocks.",true}, {18,"Lava","lava",4,800,30,{0xf06414,0xa01c08,0xffd040}},
  {20,"World Lock","lock",6,0,0,{0xf4c020,0xb0740c,0xfff29c},"Place it in a world to make it yours. Nobody else can build or break there.",false,true},
  {21,"ATM","atm",6,0,0,{0x2a66b0,0x163868,0x78c8ff},"Pays 560 gems every 24 hours. Punch it when it is ready."},
  {22,"Holiday Gem","xmas_gem",4,0,0,{0xe02840,0x801020,0xffe880},"3% chance of 50,000 gems when broken! The block does not drop back."},
  {23,"Emerald Block","emerald_blk",5,0,0,{0x1aa858,0x0a3820,0x56f098},"A precious decorative block from the Emerald Pack."},
  {24,"Sapphire Block","sapphire_blk",5,0,0,{0x1c58c8,0x0a1c48,0x58a8ff},"A deep blue block from the Sapphire Pack."},
  {25,"Neon Block","neon_blk",3,0,0,{0x20f8ff,0x181432,0xff28c8},"A neon block that glows in the dark."},
  {26,"Golden Frame","royal_blk",4,0,0,{0xffd84a,0x5c1028,0xffe880},"A gold-trimmed block from the Royal Pack."},
  {27,"Candy Block","candy_blk",3,0,0,{0xe0283c,0x601018,0xfff8f8},"A sweet striped candy block."},
  {28,"Sugarcane","sugarcane",3,200,65,{0x58c838,0x2c781c,0xa8f470},"Grows fast and drops plenty of gems!"},
  {29,"Chandelier","chandelier",5,480,220,{0xffd84a,0x8a580c,0xfff8b0},"The legendary farmable! Drops loads of gems and gives off light."},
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
  {221,"Loyal Dog",0,0,0,0,{},"A loyal dog runs alongside you everywhere.",false,false,"pet",90}, {222,"Playful Cat",0,0,0,0,{},"A cat follows beside you, when it feels like it.",false,false,"pet",95}, {223,"Baby Dragon",0,0,0,0,{},"A baby dragon flies beside you.",false,false,"pet",380}, {224,"Waddle Penguin",0,0,0,0,{},"A penguin waddles cheerfully beside you.",false,false,"pet",150}, {225,"Bouncy Slime",0,0,0,0,{},"A friendly slime bounces beside you.",false,false,"pet",120},
  {42,"Water","water",2,0,0,{0x3c90e8,0x2060c0,0xe8fbff},"Pour it anywhere and swim in it. Deep water takes your breath away."},
  {43,"Old Boot","fish_boot",1,0,2,{0x8c6444,0x4c3424,0xd8c08c},"Somebody lost it in the lake."}, {44,"Sardine","fish_sardine",1,0,8,{0x88b0d0,0x3c5878,0xe8f4ff},"A small silver fish."}, {45,"Carp","fish_carp",1,0,20,{0xc08c3c,0x5c3c10,0xffe0a0},"It lives in every lake."},
  {46,"Trout","fish_trout",1,0,40,{0x68a878,0x244c38,0xf8c8b8},"A spotted fish that fights back."}, {47,"Pufferfish","fish_puffer",1,0,90,{0xf4d040,0x8c6410,0xfffbe0},"Handle with care."}, {48,"Golden Koi","fish_koi",1,0,250,{0xffb020,0xa04808,0xfff4c0},"The luckiest catch of all."},
  {226,"Fishing Rod",0,0,0,0,{},"Wear it and click on water to cast. Click again as soon as the float dips.",false,false,"hand",60},
  {227,"Spiky Blonde Hair",0,0,0,0,{},"Wild golden spiky hair.",false,false,"hair",45},
  {228,"Flame Spiky Hair",0,0,0,0,{},"Fiery crimson spiky hair.",false,false,"hair",55},
  {229,"Midnight Spiky Hair",0,0,0,0,{},"Jet-black spiky hair.",false,false,"hair",50},
  {230,"Long Chestnut Hair",0,0,0,0,{},"Flowing chestnut brown locks.",false,false,"hair",65},
  {231,"Sakura Long Hair",0,0,0,0,{},"Soft blossom-pink flowing hair.",false,false,"hair",85},
  {232,"Frost Long Hair",0,0,0,0,{},"Shimmering ice-blue long hair.",false,false,"hair",90},
  {233,"Ash Wolf Cut",0,0,0,0,{},"Messy ash-blonde curtain hair.",false,false,"hair",70},
  {234,"Cyber Neon Bob",0,0,0,0,{},"Glowing cyan bob cut.",false,false,"hair",110},
  {235,"Emerald Ponytail",0,0,0,0,{},"Vibrant green tied ponytail.",false,false,"hair",75},
  {236,"Violet Twin Tails",0,0,0,0,{},"Royal violet twin tails.",false,false,"hair",115},
  {237,"Curly Afro",0,0,0,0,{},"Classic voluminous curly afro.",false,false,"hair",60},
  {238,"Blue Pompadour",0,0,0,0,{},"Tall midnight-blue pompadour.",false,false,"hair",95},
  {239,"Silver Shag",0,0,0,0,{},"Platinum silver layered hair.",false,false,"hair",105},
  {240,"Neon Mohawk",0,0,0,0,{},"Bold magenta punk mohawk.",false,false,"hair",120},
  {241,"Ninja Headband",0,0,0,0,{},"Steel-plated shinobi headband.",false,false,"head",130},
  {242,"Wizard Hat",0,0,0,0,{},"Starry midnight wizard hat.",false,false,"head",175},
  {243,"Samurai Kabuto",0,0,0,0,{},"Crimson and gold horned kabuto.",false,false,"head",280},
  {244,"Cat Ears Beanie",0,0,0,0,{},"Cozy pink knit cat-ear beanie.",false,false,"head",140},
  {245,"Viking Helmet",0,0,0,0,{},"Steel horned viking helm.",false,false,"head",210},
  {246,"Cowboy Hat",0,0,0,0,{},"Classic leather frontier hat.",false,false,"head",125},
  {247,"Angel Halo",0,0,0,0,{},"A floating halo of golden light.",false,false,"head",340},
  {248,"Devil Horns",0,0,0,0,{},"Sharp crimson demon horns.",false,false,"head",310},
  {249,"Royal Crimson Cape",0,0,0,0,{},"Rich crimson cape with gold trim.",false,false,"back",320},
  {250,"Shadow Cloak",0,0,0,0,{},"Dark obsidian cape with violet trim.",false,false,"back",360},
  {251,"Frost Cape",0,0,0,0,{},"Glacier-blue winter cape.",false,false,"back",330},
  {252,"Phoenix Cape",0,0,0,0,{},"Blazing orange flame cape.",false,false,"back",390},
  {253,"Sakura Cape",0,0,0,0,{},"Delicate blossom-pink cape.",false,false,"back",340},
  {254,"Starlight Cape",0,0,0,0,{},"Indigo cape embroidered with gold stars.",false,false,"back",410},
  {255,"Cyber Jet Wings",0,0,0,0,{},"Boosted neon jet wings. Lets you jump once more in mid-air.",false,false,"back",440},
  {256,"Butterfly Wings",0,0,0,0,{},"Vibrant magenta butterfly wings. Lets you jump once more in mid-air.",false,false,"back",430},
  {257,"Shadow Bat Wings",0,0,0,0,{},"Dark violet bat wings. Lets you jump once more in mid-air.",false,false,"back",450},
  {258,"Crystal Fairy Wings",0,0,0,0,{},"Mint fairy wings. Lets you jump once more in mid-air.",false,false,"back",435},
  {259,"Black Street Jacket",0,0,0,0,{},"Sleek black zip jacket over white tee.",false,false,"shirt",90},
  {260,"Crimson Varsity Jacket",0,0,0,0,{},"Classic red and cream varsity jacket.",false,false,"shirt",105},
  {261,"Cyber Techwear",0,0,0,0,{},"Dark jacket lined with glowing cyan strips.",false,false,"shirt",195},
  {262,"Ninja Gi",0,0,0,0,{},"Dark indigo shinobi outfit with red sash.",false,false,"shirt",165},
  {263,"Royal Knight Armor",0,0,0,0,{},"Polished silver plate with sapphire crest.",false,false,"shirt",290},
  {264,"Shadow Demon Armor",0,0,0,0,{},"Obsidian plate with glowing crimson core.",false,false,"shirt",330},
  {265,"Wizard Robe",0,0,0,0,{},"Mystic midnight robe with gold trim.",false,false,"shirt",200},
  {266,"Sakura Kimono",0,0,0,0,{},"Traditional pink kimono with golden obi.",false,false,"shirt",215},
  {267,"Mint Pastel Sweater",0,0,0,0,{},"Soft oversized mint-green sweater.",false,false,"shirt",85},
  {268,"Emerald Tunic",0,0,0,0,{},"Adventurer's forest-green tunic.",false,false,"shirt",110},
  {269,"Black Cargo Pants",0,0,0,0,{},"Dark tactical cargo trousers.",false,false,"pants",75},
  {270,"Shadow Ninja Pants",0,0,0,0,{},"Flexible shinobi leg wraps.",false,false,"pants",125},
  {271,"Knight Silver Greaves",0,0,0,0,{},"Armored silver leg plates.",false,false,"pants",220},
  {272,"Cyber Neon Sneakers",0,0,0,0,{},"High-tops with glowing cyan soles.",false,false,"feet",160},
  {273,"Shadow Combat Boots",0,0,0,0,{},"Heavy obsidian boots with crimson soles.",false,false,"feet",185},
  {274,"Knight Sabatons",0,0,0,0,{},"Polished steel armored boots.",false,false,"feet",230},
  {275,"Ninja Mask",0,0,0,0,{},"Stealthy dark shinobi face mask.",false,false,"face",115},
  {276,"Golden Monocle",0,0,0,0,{},"Distinguished golden monocle.",false,false,"face",145},
  {277,"Heart Glasses",0,0,0,0,{},"Stylish rose-tinted heart frames.",false,false,"face",135},
  {WORLD_CLEARER,"World Clearer","world_clearer",0,0,0,{},"Clears every block, wall, water, lava and tree in your locked world, leaving only Bedrock, Locks and the Main Door.",false,false,nullptr,120},
  {CLOUD_RING,"Cloud Ring",0,0,0,0,{},"Press up again in the air and a cloud carries you for a few seconds.",false,false,"ring",900}, {GEMINI_RING,"Gemini Ring",0,0,0,0,{},"Your twin walks beside you and does everything you do.",false,false,"ring",900},
  {WIND_RING,"Ring of Winds",0,0,0,0,{},"You run a third faster.",false,false,"ring",900}, {FORTUNE_RING,"Ring of Fortune",0,0,0,0,{},"One block in four drops extra gems.",false,false,"ring",900}, {FORCE_RING,"Ring of Force",0,0,0,0,{},"Every punch hits harder.",false,false,"ring",900},
  {DOOR_MOVER,"Door Mover","door_mover",0,0,0,{},"Tap any open tile in your locked world to move your Main Door there.",false,false,nullptr,90},
LUXURY_ITEMS_LIST
};
#include "blocks_data.hpp"
#include "sheet_data.hpp"
inline const std::vector<const Item*>& allItems() { static const auto all = [] { std::vector<const Item*> v; for (auto& i : ITEMS) v.push_back(&i); for (auto& i : BLOCKS) v.push_back(&i); for (auto& i : SHEET_BLOCKS) v.push_back(&i); return v; }(); return all; }
inline const Item* item(int k) { static const auto tab = [] { int mx = BLOCK+SEED; for (auto* i : allItems()) mx = std::max(mx, i->id); std::vector<const Item*> v(mx+1); for (auto* i : allItems()) v[i->id] = i; return v; }(); return k > 0 && k < int(tab.size()) ? tab[k] : nullptr; }
inline const int RECIPES[][3] = {{1,2,5},{1,5,7},{1,7,8},{2,7,3},{2,5,6},{5,8,10},{2,10,9},{5,6,11},{9,11,12},{5,9,14},{2,9,15},{11,14,16},{5,18,14}};
inline const std::vector<std::array<int, 3>>& recipes() { static const auto all = [] { std::vector<std::array<int, 3>> v; for (auto& q : RECIPES) v.push_back({q[0], q[1], q[2]}); for (auto& q : BLOCK_MIXES) v.push_back({q[0], q[1], q[2]}); return v; }(); return all; }
struct Offer { const char *id, *cat; int price, item, count, seeds = 0, rareItem = 0; double rareChance = 0; };
inline const Offer SHOP[] = {
  {"pickaxe","one",100000,201,1},{"wings","one",50000,203,1},{"crown","one",25,202,1},{"diamond_sword","one",250000,218,1},
  {"lock","lock",100,20,1},
  {"seeds","pack",10,0,0,5},{"sugarcane_pack","pack",20,28,150},{"chandelier_pack","pack",50,29,100},{"atm","pack",1000,21,5},{"xmas","pack",100,22,50,0,210,0.03},
  {"emerald_pack","pack",250,23,30},{"sapphire_pack","pack",250,24,30},{"neon_pack","pack",150,25,40},{"royal_pack","pack",400,26,25,0,215,0.05},{"candy_pack","pack",75,27,40},
  {"cave","pack",8,17,20},{"glass","pack",15,14,20},{"marble","pack",20,15,20},{"lantern","pack",30,16,10},
  {"platform","pack",20,30,20},{"gold_platform","pack",60,31,20},{"bank_platform","pack",60,32,20},{"velvet","pack",80,33,25},{"vault","pack",80,34,25},
  {"love_pack","pack",500,39,25},{"furnace","fun",2500,40,1},{"rod","fun",400,226,1},{"water","fun",60,42,20},
  {"entrance","fun",150,35,1},{"musicbox","fun",1500,37,1},{"roulette","fun",2500,36,1},
  {"gold_wings","one",150000,219,1},{"devil_wings","one",120000,220,1},
  {"dog","pet",5000,221,1},{"cat","pet",5000,222,1},{"penguin","pet",9000,224,1},{"slime","pet",7000,225,1},{"dragon","pet",60000,223,1},
  {"cap","wear",15,204,1},{"shades","wear",20,205,1},{"red","wear",12,206,1},{"blue","wear",12,207,1},{"jeans","wear",14,208,1},{"boots","wear",10,209,1},
  {"hoodie","wear",1200,214,1},{"pirate","hair",2500,211,1},{"visor","wear",6000,212,1},{"cape","wear",12000,213,1},{"gold_armor","wear",15000,215,1},{"gold_pants","wear",12000,216,1},{"flame_boots","wear",18000,217,1},
  {"hair_blonde","hair",800,227,1},{"hair_red","hair",900,228,1},{"hair_black","hair",850,229,1},{"hair_brown","hair",1000,230,1},{"hair_sakura","hair",1800,231,1},{"hair_frost","hair",2000,232,1},{"hair_curtains","hair",1400,233,1},{"hair_cyberbob","hair",2400,234,1},{"hair_ponytail","hair",1500,235,1},{"hair_twintail","hair",2600,236,1},{"hair_afro","hair",1200,237,1},{"hair_pomp","hair",1900,238,1},{"hair_shag","hair",2200,239,1},{"hair_mohawk","hair",2500,240,1},
  {"ninja_band","hair",3200,241,1},{"wizard_hat","hair",4500,242,1},{"samurai","hair",8500,243,1},{"cat_beanie","hair",3800,244,1},{"viking","hair",5500,245,1},{"cowboy","hair",2800,246,1},{"halo","hair",14000,247,1},{"horns","hair",11000,248,1},
  {"cape_crimson","wear",14000,249,1},{"cape_shadow","wear",16000,250,1},{"cape_frost","wear",15000,251,1},{"cape_phoenix","wear",22000,252,1},{"cape_sakura","wear",16500,253,1},{"cape_starlight","wear",24000,254,1},
  {"jetwing","one",135000,255,1},{"bflywing","one",125000,256,1},{"shadwing","one",145000,257,1},{"fairywing","one",130000,258,1},
  {"jacket_black","wear",1800,259,1},{"varsity_red","wear",2100,260,1},{"cyber_suit","wear",5200,261,1},{"ninja_gi","wear",4200,262,1},{"knight_armor","wear",16000,263,1},{"demon_armor","wear",20000,264,1},{"wizard_robe","wear",5800,265,1},{"kimono_sakura","wear",6500,266,1},{"mint_sweater","wear",1600,267,1},{"emerald_tunic","wear",2400,268,1},
  {"cargo_black","wear",1400,269,1},{"ninja_pants","wear",3400,270,1},{"knight_pants","wear",11000,271,1},{"cyber_shoes","wear",4800,272,1},{"shadow_boots","wear",6200,273,1},{"knight_boots","wear",12000,274,1},
  {"ninja_mask","wear",2900,275,1},{"monocle","wear",4400,276,1},{"heart_glasses","wear",3600,277,1},
  {"world_clearer","lock",5000,WORLD_CLEARER,1},
  {"door_mover","lock",1500,DOOR_MOVER,1},
LUXURY_SHOP_LIST
};
// gem packs sold through Steam, prices in US cents; Steam converts them to the player's currency
struct Pack { const char* id; const char* name; int gems, cents; };
inline const Pack PACKS[] = {{"g1","Pocketful of Gems",10000,99},{"g2","Bag of Gems",55000,499},{"g3","Chest of Gems",120000,999},{"g4","Mountain of Gems",260000,1999}};
inline J packsJ() { J l = J::arr(); for (auto& k : PACKS) l.push(J::obj({{"id",k.id}, {"name",k.name}, {"gems",k.gems}, {"cents",k.cents}})); return J::obj({{"t","packs"}, {"l",l}}); }
inline int mix(int a, int b) { for (auto& r : recipes()) if ((r[0]==a && r[1]==b) || (r[0]==b && r[1]==a)) return r[2]; return 0; }
// ids: 1-99 blocks, 101-199 their seeds, 201-299 things to wear, 301-400 more blocks, 401-500 their seeds
inline bool isSeed(int n) { return (n > SEED && n < GEAR) || (n > BLOCK+SEED && n <= BLOCK+2*SEED); }
inline bool isGear(int n) { return (n > GEAR && n < BLOCK) || (n >= 601 && n < 999); }
inline bool isFish(int n) { return n >= FISH && n < FISH+6; }
inline bool isGlow(int k) { return k == LAMP || k == LAVA || k == XMAS_BLOCK || k == NEON_BLK || k == CHANDELIER || k == CRYSTAL || k == 360 || (k > 365 && k < 371) || k == 392 || k == 400 || sheetGlow(k); }
inline bool isDecorBlock(int k) { return (k >= XMAS_BLOCK && k <= CANDY_BLK) || (k >= PLATFORM && k <= WATER && k != PLATINUM) || (k > SHEET && k <= SHEET_END); }
inline bool isPlatform(int k) { return (k >= PLATFORM && k <= BANK_PLATFORM) || sheetPlat(k); }
inline const LuxuryWear* luxWear(int k) { static const auto m = [] { std::map<int, const LuxuryWear*> t; for (auto& x : LUXURY_WEAR) t[x.id] = &x; return t; }(); auto i = m.find(k); return i == m.end() ? nullptr : i->second; }
inline int itemPower(int k) { if (k == DIAMOND_SWORD) return 4; if (k == XMAS_PICKAXE) return 3; if (k == PICKAXE) return 2; if (auto* l = luxWear(k)) return l->power; return 1; }
inline bool isWings(int k) { if (k == WINGS || k == GOLD_WINGS || k == DEVIL_WINGS || (k >= 255 && k <= 258)) return true; auto* l = luxWear(k); return l && l->wing; }
inline bool isItem(int n) { const Item* i = item(isSeed(n) ? n-SEED : n); return i && (isGear(n) ? i->wear != nullptr : isSeed(n) ? i->grow > 0 : i->grow > 0 || isFish(n) || i->lock || i->id == ATM || isDecorBlock(i->id) || isSpecialTool(i->id)); }
inline std::string nameOfItem(int n) { const Item* i = item(isSeed(n) ? n-SEED : n); return !i ? "?" : isSeed(n) ? std::string(i->name)+" Seed" : i->name; }
// one thing in the store: some items, random seeds, or both. The admin panel can change all of it.
struct Deal { std::string id, cat, title, info; int price = 0, seeds = 0, rareItem = 0; double rareChance = 0; bool gold = false, star = false, on = true; std::vector<std::pair<int,int>> items;
  bool single() const { return items.size() == 1 && !seeds; }
  std::string name() const { return !title.empty() ? title : single() ? nameOfItem(items[0].first) : items.empty() ? "Seed Pack" : "Item Pack"; }
  std::string about() const { if (!info.empty()) return info; std::string s; if (single()) { const Item* i = isSeed(items[0].first) ? nullptr : item(items[0].first); s = i && i->info && *i->info ? i->info : isSeed(items[0].first) ? "Plant it on top of a block." : "A block, ready to place."; }
    else { s = "Contains "; for (size_t k = 0; k < items.size(); k++) s += (!k ? "" : k+1 == items.size() && !seeds ? " and " : ", ")+std::to_string(items[k].second)+" "+nameOfItem(items[k].first); if (seeds) s += (items.empty() ? "" : " and ")+std::to_string(seeds)+" random seeds"; s += "."; }
    if (rareItem) { char b[32]; snprintf(b, 32, " %.4g%% chance of ", rareChance*100); s += b+nameOfItem(rareItem)+"!"; } return s; } };
inline const std::vector<Deal>& firstShop() { static const auto all = [] { std::vector<Deal> l; for (auto& o : SHOP) { Deal d; d.id = o.id; d.cat = o.cat; d.price = o.price; d.seeds = o.seeds; d.rareItem = o.rareItem; d.rareChance = o.rareChance; const int k = o.item; if (k) d.items = {{k, o.count}}; if (k == ATM || k == XMAS_BLOCK || k == SUGARCANE || k == CHANDELIER) d.cat = "farm"; d.star = k == DIAMOND_SWORD || d.price >= 1000000;
    d.gold = k == PICKAXE || k == XMAS_BLOCK || k == DIAMOND_SWORD || k == ROYAL_BLK || k == CHANDELIER || k == GOLD_WINGS || k == LOVE || d.price >= 50000; if (k == XMAS_BLOCK) d.info = "Contains 50 Holiday Gems (3% chance of a Holiday Pickaxe). Each block has a 3% chance of 50,000 gems!"; if (k == ROYAL_BLK) d.info = "Contains 25 Golden Frames. 5% chance of Golden Armor!";
    static const std::map<int, const char*> T = {{ATM,"ATM Pack"},{XMAS_BLOCK,"Holiday Pack"},{SUGARCANE,"Sugarcane Pack"},{CHANDELIER,"Chandelier Pack"},{EMERALD_BLK,"Emerald Pack"},{SAPPHIRE_BLK,"Sapphire Pack"},{NEON_BLK,"Neon Pack"},{ROYAL_BLK,"Royal Pack"},{CANDY_BLK,"Candy Pack"}}; if (auto t = T.find(k); t != T.end()) d.title = t->second; l.push_back(d); }
    for (int f = 0; f < int(std::size(FAMILIES)); f++) { Deal d; d.id = "fam"+std::to_string(f+1); d.cat = "block"; d.title = FAMILIES[f]; d.price = 80+f*20; for (int n = 1; n <= 5; n++) d.items.push_back({BLOCK+f*5+n, 5}); l.push_back(d); }
    for (size_t f = 0; f < SHEET_SETS.size(); f++) { Deal d; d.id = "set"+std::to_string(f+1); d.cat = "block"; d.title = SHEET_SETS[f].name; d.price = SHEET_SETS[f].price; for (int k : SHEET_SETS[f].items) d.items.push_back({k, 5}); l.push_back(d); } return l; }(); return all; }
inline J dealJ(const Deal& d) { J l = J::arr(); for (auto& [k, n] : d.items) l.push(J::list({k, n})); return J::obj({{"id",d.id}, {"cat",d.cat}, {"title",d.title}, {"info",d.info}, {"price",d.price}, {"seeds",d.seeds}, {"rareItem",d.rareItem}, {"rareChance",d.rareChance}, {"gold",d.gold}, {"star",d.star}, {"on",d.on}, {"items",l}}); }
inline J catalogJ(const std::vector<Deal>& shop = firstShop()) {
  J its = J::arr(), sh = J::arr();
  for (auto* q : allItems()) { const Item& I = *q;
    J c = J::list({int(I.c[0]), int(I.c[1]), int(I.c[2])});
    const bool glow = isGlow(I.id);
    int power = itemPower(I.id);
    J o = J::obj({{"id",I.id}, {"name",I.name}, {"img",I.img ? I.img : ""}, {"hp",I.hp}, {"grow",I.grow}, {"gem",I.gem},
      {"c",c}, {"info",I.info ? I.info : ""}, {"bg",I.bg}, {"lock",I.lock}, {"wear",I.wear ? I.wear : ""},
      {"rare",I.rare}, {"decor",isDecorBlock(I.id)}, {"glow",glow}, {"power",power}});
    its.push(o);
  }
  // item and count are what games before version 7 look at
  for (auto& d : shop) if (d.on) { J o = dealJ(d); o.set("title", d.name()); o.set("info", d.about()); o.set("item", d.items.empty() ? 0 : d.items[0].first); o.set("count", d.items.empty() ? 0 : d.items[0].second); sh.push(o); }
  return J::obj({{"t","catalog"}, {"items",its}, {"shop",sh}});
}
inline bool solid(int k) { return k > 0 && k != DOOR && k != ENTRANCE && k != WATER && k != CHANDELIER && k != ATM && k != LAMP && !isPlatform(k) && !sheetOpen(k); }
inline int fdiv(double v) { return int(std::floor(v/T)); }

using Map = std::vector<unsigned short>;
struct Tree { int k; double end; int n; bool mixed; };
struct Drop { int id, item, n; double x, y, from, born; };
struct Profile { std::map<int,int> inv; int gems = 0; double seen = 0; int lv = 1, xp = 0; double made = 0, played = 0; std::string name, nick = ""; std::map<std::string,int> worn; bool mod = false; double mute = 0; struct { int stage = 0, need = 0, have = 0, item = 0, done = 0; } quest;   // nick = name fixed by the admin
  bool blank() const { return !gems && inv.empty() && lv < 2 && !xp && nick.empty() && !mod && !mute && !quest.stage && !quest.done; } };
using Profiles = std::map<std::string, std::shared_ptr<Profile>>;
inline bool ours(const std::string& world) { return world == "START" || (world == "CARNIVAL" && WW != OLD_W); }   // built by hand, open to everyone
inline int xpNeed(int lv) { return 50*(lv*lv+2); }   // to get from this level to the next
struct Player { int id; std::string token, name, flag; std::shared_ptr<Profile> prof; double x, y, cool = 0, talk = 0, told = 0; J s = J(); bool moved = false, hidden = false; };   // hidden = a moderator nobody else sees
struct Env { std::function<void(int, const J&)> send; std::function<double()> now, rand; const std::vector<Deal>* shop = nullptr; };

inline bool goodToken(const std::string& t) { if (t.size() < 16 || t.size() > 64) return false; for (char c : t) if (!isalnum((unsigned char)c) && c != '-') return false; return true; }
inline std::string newToken() { static std::random_device rd; std::string s; char b[9]; for (int i = 0; i < 4; i++) { snprintf(b, 9, "%08x", unsigned(rd())); s += b; } return s; }
inline J bagJ(const std::map<int,int>& m) { J o = J::obj(); for (auto& [k, n] : m) o.set(std::to_string(k), n); return o; }
inline J wornJ(const std::map<std::string,int>& m) { J o = J::obj(); for (auto& [k, n] : m) o.set(k, n); return o; }

// puts something from the store into a bag; returns why it cannot, or nothing
inline std::string deliver(Profile& p, const Deal& o, Env& env, std::map<int,int>& got, bool* lucky = nullptr) {
  auto have = [&](int k) { auto i = p.inv.find(k); return i == p.inv.end() ? 0 : i->second; }; auto give = [&](int k, int n) { p.inv[k] = std::min(MAX, have(k)+n); got[k] += n; if (const char* w = isGear(k) ? item(k)->wear : nullptr) p.worn[w] = k; };
  if (o.single() && isGear(o.items[0].first) && have(o.items[0].first)) return "You already own this item"; for (auto& [k, n] : o.items) if (have(k)+n > MAX) return "Your inventory is full";
  for (auto& [k, n] : o.items) give(k, n); for (int n = 0; n < o.seeds; n++) { static const int L[] = {1,2,5,7,8}; give(SEED+L[std::min(4, int(env.rand()*5))], 1); }
  if (o.rareItem && !have(o.rareItem) && env.rand() < o.rareChance) { give(o.rareItem, 1); if (lucky) *lucky = true; } return ""; }

class World {
 public:
  std::string name; Env& env; Profiles& profiles; Map map, bg; bool dirty = false, touched = false, hand = false;
  std::string ownerToken, ownerName; std::map<int, Player> players; std::map<int, Tree> trees; std::map<int, double> atms; std::map<int, Drop> drops; int nextDrop = 1;
  struct Gate { std::string label, id, to; bool open = true; }; std::map<int, Gate> gates;   // doors people place; `to` is "id", "WORLD" or "WORLD:id"
  struct Tune { int n; double at; }; std::map<int, Tune> tunes; struct Spin { int n = -1; double end = 0; int by = 0; }; std::map<int, Spin> spins;
  struct Friend { int n; std::string token, name; }; std::vector<Friend> access; int nextFriend = 1;   // who else may build under the world lock
  // Two people swapping things. Stage 1: both fill their side, stage 2: both look once more. Every change bumps v and takes both back to stage 1.
  struct Trade { int who[2]; int stage = 1, v = 1; std::map<int,int> items[2]; bool ok[2] = {false, false}; };
  std::vector<Trade> trades; struct Ask { int to; double at; }; std::map<int, Ask> asks;
  struct Mob { int kind, hp; double x, y, vx = 0, vy = 0; bool face = false, ground = false; double turn = 0, stun = 0; int dir = 0; };   // kind 0 = zombie, 1 = bat
  std::map<int, Mob> mobs; int nextMob = 1; double mobT = 0, spawnT = 0; bool beat = false; std::set<int> sees;
  struct Line { int key; double bite, until = 0; }; std::map<int, Line> lines;   // who is fishing where; until > 0 while a fish pulls
  static constexpr int TRADE_SLOTS = 4, FRIENDS = 20; static constexpr double ASK_MS = 20000;
  struct Hurt { int n; double at; }; std::map<int, Hurt> dmg;
  int spawnX = SPAWN, spawnY = GY - 1;

  World(Env& e, Profiles& p, std::string n, const J& save = J()) : name(std::move(n)), env(e), profiles(p) {
    // a world from before worlds grew: it moves unchanged into the middle of new land, entrance on entrance
    const bool grow = WW != OLD_W && packed(save["map"]) == OLD_W*OLD_H; const int ox = SPAWN-OLD_SPAWN, oy = GY-OLD_GY; auto place = [&](int key) { return grow && key >= 0 && key < OLD_W*OLD_H ? (key/OLD_W+oy)*WW+key%OLD_W+ox : grow ? -1 : key; };
    if (grow) { Map m, b; generate(OLD_SPAWN+1); if (!unpack(save["map"], m, OLD_W*OLD_H)) return; if (!unpack(save["bg"], b, OLD_W*OLD_H)) { b.assign(OLD_W*OLD_H, 0); std::fill(b.begin()+OLD_GY*OLD_W, b.end(), CAVE); }
      for (int x = 0; x < OLD_W; x++) { for (int y = 0; y < oy; y++) map[y*WW+x+ox] = bg[y*WW+x+ox] = 0; for (int y = 0; y < OLD_H; y++) { const int k = y*OLD_W+x; if (y >= OLD_H-2 && m[k] == BEDROCK) continue; map[place(k)] = m[k]; bg[place(k)] = b[k]; } } }
    else if (!unpack(save["map"], map)) { if (ours(name) && WW != OLD_W) { if (name == "START") town(); else carnival(); } else generate(); return; }
    hand = save["hand"].yes(); touched = true; if (!grow && !unpack(save["bg"], bg)) { bg.assign(WW*WH, 0); std::fill(bg.begin()+GY*WW, bg.end(), CAVE); }
    ownerToken = save["owner"]["token"].s; ownerName = save["owner"]["name"].s;
    if (!ownerToken.empty()) for (auto& f : save["owner"]["access"].a) if (goodToken(f["token"].s) && int(access.size()) < FRIENDS) access.push_back({nextFriend++, f["token"].s, f["name"].s});
    for (auto& t : save["trees"].a) if (t.a.size() == 2) { int k = t.a[1]["k"].i(), key = place(t.a[0].i(-1)); if (key >= 0 && key < WW*WH && item(k) && item(k)->grow) trees[key] = {k, t.a[1]["end"].num(), t.a[1]["n"].i(2), t.a[1]["mixed"].yes()}; }
    for (auto& a : save["atms"].a) if (a.a.size() == 2) { int key = place(a.a[0].i(-1)); if (key >= 0 && key < WW*WH && map[key] == ATM) atms[key] = a.a[1].num(); }
    for (int key = 0; key < WW*WH; key++) if (map[key] == ATM && !atms.count(key)) atms[key] = env.now()+ATM_CD;
    for (auto& g : save["gates"].a) if (g.a.size() == 2) { int key = place(g.a[0].i(-1)); if (key >= 0 && key < WW*WH && map[key] == ENTRANCE) gates[key] = {clean(g.a[1]["label"].s, 24), doorId(g.a[1]["id"].s), target(g.a[1]["to"].s), g.a[1]["open"].yes()}; }
    for (auto& g : save["tunes"].a) if (g.a.size() == 2) { int key = place(g.a[0].i(-1)), n = g.a[1].i(); if (key >= 0 && key < WW*WH && map[key] == MUSICBOX && n > 0 && n <= NTUNES) tunes[key] = {n, env.now()}; }
    for (auto& d : save["drops"].a) { int it = d["item"].t == J::Str ? GEM : d["item"].i(); if (it != GEM && !isItem(it)) continue; Drop q{d["id"].i(), it, d["n"].i(1), d["x"].num(), d["y"].num(), d["from"].num(), d["born"].num()}; if (grow) { q.x += ox*T; q.y += oy*T; q.from += oy*T; } drops[q.id] = q; nextDrop = std::max(nextDrop, q.id+1); }
    if (save["spawn"].t == J::Arr && save["spawn"].a.size() == 2) {
      int sx = save["spawn"].a[0].i(-1), sy = save["spawn"].a[1].i(-1);
      if (grow && sx >= 0 && sy >= 0) { sx += ox; sy += oy; }
      if (sx >= 0 && sx < WW && sy > 0 && sy < WH - 1) { spawnX = sx; spawnY = sy; }
    }
    if (!grow && WW != OLD_W && !save["wild"].yes() && ownerToken.empty()) wild(11);   // worlds from before there were lakes, as long as nobody owns them
  }
  J save() const {
    J o = J::obj({{"map", pack(map)}, {"bg", pack(bg)}, {"wild", true}, {"owner", ownerJ()}, {"spawn", J::list({spawnX, spawnY})}}), t = J::arr(), a = J::arr(), d = J::arr();
    for (auto& [k, v] : trees) t.push(J::list({k, J::obj({{"k", v.k}, {"end", v.end}, {"n", v.n}, {"mixed", v.mixed}})}));
    for (auto& [k, v] : atms) a.push(J::list({k, v}));
    for (auto& [k, v] : drops) d.push(dropJ(v));
    J g = J::arr(), u = J::arr(); for (auto& [k, v] : gates) g.push(J::list({k, J::obj({{"label",v.label}, {"id",v.id}, {"to",v.to}, {"open",v.open}})})); for (auto& [k, v] : tunes) u.push(J::list({k, v.n})); o.set("gates", g); o.set("tunes", u);
    if (hand) o.set("hand", true); o.set("trees", t); o.set("atms", a); o.set("drops", d); return o;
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
      if (WW != OLD_W && y > std::max(top[x], GY)+5 && y < WH-4 && k != LAVA && std::sin(x/6.5+p[3]+1.4*std::sin(y/4.+p[4]))+std::sin(y/3.1+p[5]+std::sin(x/9.+p[6])) > 1.3) k = 0; }
    if (WW != OLD_W) wild(level);
    map[(GY-1)*WW+SPAWN] = DOOR; map[GY*WW+SPAWN] = BEDROCK; spawnX = SPAWN; spawnY = GY - 1;
  }
  // START, built by hand: x counts from the entrance, h from the ground up (0 is where people stand)
  static constexpr int TOWN = 48;
  bool guarded(const Player& p, int i) const { return hand && std::abs(i-SPAWN) <= TOWN && !p.prof->mod; }
  void ground() {
    generate(TOWN+3); hand = true; for (int x = -TOWN; x <= TOWN; x++) for (int h = -16; h < GY; h++) { const int key = (GY-1-h)*WW+SPAWN+x; map[key] = h >= 0 ? 0 : h < -3 && unsigned(x*7919+h*104729+x*x*31+h*x*17)%11 < 2 ? 2 : 1; bg[key] = h >= 0 ? 0 : CAVE; }
    map[(GY-1)*WW+SPAWN] = DOOR; map[GY*WW+SPAWN] = BEDROCK; }
  void town() {
    auto F = [&](int x, int h, int k) { map[(GY-1-h)*WW+SPAWN+x] = k; }; auto B = [&](int x, int h, int k) { bg[(GY-1-h)*WW+SPAWN+x] = k; };
    auto rect = [](int x0, int x1, int h0, int h1, auto f) { for (int x = x0; x <= x1; x++) for (int h = h0; h <= h1; h++) f(x, h); };
    auto door = [&](int x, int h, const char* label, const char* id, const char* to) { F(x, h, ENTRANCE); gates[(GY-1-h)*WW+SPAWN+x] = {label, id, to, true}; };
    ground();
    // square: paved, an arch around the entrance, two fountains
    rect(-10, 10, -1, -1, [&](int x, int h) { if (x) F(x, h, x%5 == 0 ? 1003 : 1001); }); rect(-10, 10, -2, -2, [&](int x, int h) { F(x, h, 1013); });
    rect(-2, 2, 0, 4, [&](int x, int h) { B(x, h, 1026); }); for (int x : {-3, 3}) rect(x, x, 0, 4, [&](int x, int h) { B(x, h, 1016); }); rect(-4, 4, 5, 5, [&](int x, int h) { B(x, h, 1001); }); rect(-2, 2, 6, 6, [&](int x, int h) { B(x, h, x ? 1004 : 1022); });
    F(0, 4, CHANDELIER); F(-1, 0, 1100); F(1, 0, 1100); F(-4, 6, 1091); F(4, 6, 1091); for (int s : {-1, 1}) { F(s*5, 0, 1116); F(s*7, 0, 1091); F(s*10, 0, 1118); }
    // a house: back wall, log frame, plank floor upstairs, stepped roof
    auto house = [&](int a, int b, int wall, int upper, int frame, int roof) {
      rect(a, b, -1, -1, [&](int x, int h) { F(x, h, 3); }); rect(a+1, b-1, 0, 3, [&](int x, int h) { B(x, h, wall); }); rect(a+1, b-1, 4, 7, [&](int x, int h) { B(x, h, upper); });
      for (int x : {a, b}) rect(x, x, 0, 7, [&](int x, int h) { B(x, h, frame); }); rect(a, b, 4, 4, [&](int x, int h) { F(x, h, 3); });
      for (int n = 0; n < 4; n++) rect(a-1+n*(n > 1 ? 2 : 1), b+1-n*(n > 1 ? 2 : 1), 8+n, 8+n, [&](int x, int h) { F(x, h, roof); if (n) B(x, h, roof); }); for (int x : {a+3, b-3}) { B(x, 2, 1021); B(x, 6, 1021); } };
    // store on the right
    house(13, 25, 1023, 376, 346, 336); F(22, 4, PLATFORM); F(23, 4, PLATFORM); F(24, 1, PLATFORM); F(23, 2, PLATFORM); F(24, 4, PLATFORM);
    F(15, 0, 1050); F(16, 0, 1051); F(18, 0, 1042); F(19, 0, 1047); F(20, 0, 1049); F(19, 3, CHANDELIER); F(15, 3, 1088); F(12, 3, 1092); F(17, 2, 1095);
    F(15, 5, 1052); F(16, 5, MUSICBOX); F(18, 5, 1046); F(19, 5, 1047); F(20, 5, 1046); F(19, 7, 1055); F(14, 5, 1098); F(18, 7, 1089); F(20, 7, 1089); tunes[(GY-1-5)*WW+SPAWN+16] = {2, env.now()};
    // library on the left, a bedroom above it
    house(-25, -13, 33, 378, 350, 339); for (int x : {-22, -23, -24}) F(x, 4, PLATFORM); F(-24, 1, PLATFORM); F(-23, 2, PLATFORM);
    F(-14, 0, 1098); F(-15, 0, 1043); F(-16, 0, 1044); F(-17, 0, 1043); F(-19, 0, 1046); F(-20, 0, 1047); F(-21, 0, 1053); F(-15, 1, 1044); F(-16, 1, 1043); F(-17, 1, 1044); F(-19, 3, CHANDELIER); F(-19, 2, 1097); F(-12, 3, 1092);
    F(-15, 5, 1045); F(-16, 5, 1047); F(-18, 5, 1105); F(-20, 5, 1048); F(-17, 7, 1090); F(-18, 6, 1096); F(-14, 5, 1087);
    // garden: pond with a bridge, a cherry tree to climb, flowers
    for (int x = -43; x <= -36; x++) { const int d = x == -43 || x == -36 ? 1 : x == -42 || x == -37 ? 2 : 3; for (int h = -1; h >= -d; h--) { F(x, h, WATER); B(x, h, 0); } F(x, -d-1, 5); } rect(-44, -35, 1, 1, [&](int x, int h) { F(x, h, PLATFORM); }); F(-45, 0, PLATFORM); F(-34, 0, PLATFORM); F(-44, 2, 1091); F(-35, 2, 1091);
    rect(-31, -30, 0, 8, [&](int x, int h) { B(x, h, 348); }); for (auto [x, h] : {std::pair{-32, 2}, {-29, 4}, {-32, 6}, {-29, 8}}) F(x, h, 1059);
    const int crown[][3] = {{9, -34, -30}, {10, -35, -26}, {11, -34, -27}, {12, -33, -28}, {13, -31, -30}}; for (auto& c : crown) rect(c[1], c[2], c[0], c[0], [&](int x, int h) { F(x, h, (x+h*3)%7 == 0 ? 1028 : 1030); }); F(-29, 9, 0); rect(-34, -33, 9, 9, [&](int x, int h) { F(x, h, 1030); }); F(-29, 10, 1059); F(-29, 11, 1059); F(-29, 12, 1059); F(-31, 14, 1055); F(-33, 8, 1090); F(-27, 9, 1090);
    F(-33, 0, 1102); F(-32, 0, 1101); F(-29, 0, 1101); F(-28, 0, 1102); F(-27, 0, 1109); F(-46, 0, 1106); F(-47, 0, 1107); F(-26, 0, 1091);
    // playground: trampoline, clouds to jump on, a wheel, a lift into the sky
    F(27, 0, 1091); F(29, 0, 1065); F(30, 0, 1065); rect(32, 34, 4, 4, [&](int x, int h) { F(x, h, GOLD_PLATFORM); }); rect(28, 30, 8, 8, [&](int x, int h) { F(x, h, 1061); }); rect(33, 35, 11, 11, [&](int x, int h) { F(x, h, 1061); }); F(33, 5, 1054); F(29, 9, 1114);
    rect(32, 34, 1, 3, [&](int x, int h) { B(x, h, 1018); }); F(33, 2, ROULETTE); F(32, 0, 1112); F(34, 0, 1112);
    rect(38, 38, 0, 15, [&](int x, int h) { F(x, h, 1066); }); for (int x : {37, 39}) { rect(x, x, 0, 2, [&](int x, int h) { B(x, h, 1014); }); F(x, 3, 1090); } F(41, 0, 1106); F(42, 0, 1098); F(44, 0, 1107); F(46, 0, 1106); F(47, 0, 1091); F(-48, 0, 1091);
    // sky garden above the square
    for (int n = 0; n < 4; n++) rect(-9+n*2, 9-n*2, 15-n, 15-n, [&](int x, int h) { F(x, h, n ? n == 3 ? 2 : 1 : 1); }); for (int x = 12; x < 37; x += 6) rect(x, std::min(37, x+3), 14+x/6%2, 14+x/6%2, [&](int x, int h) { F(x, h, 1061); });
    const char* heart[] = {".##.##.", "#######", "#######", ".#####.", "..###..", "...#..."}; for (int j = 0; j < 6; j++) for (int i = 0; i < 7; i++) if (heart[j][i] == '#') B(i-3, 22-j, (i == 1 && j == 1) || (i == 2 && j == 0) ? 330 : 342);
    F(-8, 16, 1106); F(-6, 16, 1101); F(-4, 16, 1091); F(4, 16, 1091); F(6, 16, 1102); F(8, 16, 1106); F(2, 16, 1116); door(-2, 16, "Back to the square", "SKY", "SQUARE");
    // crystal grotto under the square
    rect(-20, 20, -12, -7, [&](int x, int h) { const int roof = std::abs(x) > 17 ? -9 : std::abs(x) > 12 ? -8 : -7; if (h > roof) return; F(x, h, 0); B(x, h, (x+40)/6%2 ? 1011 : 1012); }); rect(-20, 20, -13, -13, [&](int x, int h) { F(x, h, x%4 ? 1005 : 1006); });
    for (int x = 5; x <= 11; x++) { F(x, -13, WATER); F(x, -14, x == 5 || x == 11 ? 1007 : WATER); F(x, -15, 1007); }
    const int gem[] = {341, 344, 343, 342}; int q = 0; for (int x : {-18, -14, -9, -4, 4, 9, 14, 18}) { const int roof = std::abs(x) > 17 ? -9 : std::abs(x) > 12 ? -8 : -7; F(x, roof, gem[q++%4]); } F(-16, -12, 344); F(-15, -12, 341); F(-15, -11, 341); F(15, -12, 343); F(16, -12, 342); F(16, -11, 342);
    for (int x : {-11, -6, 3, 13}) F(x, -12, 1104); F(-19, -12, 1103); F(19, -12, 1114); F(-8, -10, LAMP); F(8, -10, LAMP); F(-13, -12, 1036); door(0, -12, "Back to the square", "CAVE", "SQUARE");
    door(11, 0, "To the CARNIVAL!", "CARNIVAL", "CARNIVAL:GATE"); door(-8, 0, "Crystal Grotto", "SQUARE", "CAVE"); door(8, 0, "Sky Garden", "SQUARE2", "SKY");
    for (int key = 0; key < WW*WH; key++) if (map[key] != ENTRANCE) gates.erase(key);
  }
  // CARNIVAL: a fairground with a wheel, a pond to fish in and the big top, where the Ringmaster stands
  static constexpr int MASTER = 23;
  void carnival() {
    ground(); auto F = [&](int x, int h, int k) { map[(GY-1-h)*WW+SPAWN+x] = k; }; auto B = [&](int x, int h, int k) { bg[(GY-1-h)*WW+SPAWN+x] = k; }; auto stripe = [](int x) { return (x+400)/2%2 ? 302 : 301; };
    auto rect = [](int x0, int x1, int h0, int h1, auto f) { for (int x = x0; x <= x1; x++) for (int h = h0; h <= h1; h++) f(x, h); };
    rect(-35, 46, -1, -1, [&](int x, int h) { if (x) F(x, h, x%6 ? 3 : 26); });
    // gate, strings of paper lanterns, balloons
    for (int x : {-4, 4}) rect(x, x, 0, 5, [&](int x, int h) { B(x, h, 27); }); rect(-5, 5, 6, 6, [&](int x, int h) { B(x, h, stripe(x*2)); }); rect(-3, 3, 7, 7, [&](int x, int h) { B(x, h, x ? 25 : 1022); }); rect(-3, 3, 0, 5, [&](int x, int h) { B(x, h, 378); });
    for (int x = -2; x <= 2; x += 2) F(x, 5, 1088); F(-5, 7, 1090); F(5, 7, 1090); const int fly[][2] = {{-11, 9}, {-8, 12}, {-5, 10}, {-2, 14}, {1, 11}, {5, 13}, {7, 10}, {38, 12}, {41, 15}, {44, 12}, {-40, 11}, {-37, 14}, {-43, 13}}; int q = 0; for (auto& b : fly) B(b[0], b[1], 366+q++%5);
    F(-2, 0, 1100); F(2, 0, 1100); gates[(GY-1)*WW+SPAWN+5] = {"Back to START", "GATE", "START:CARNIVAL", true}; F(5, 0, ENTRANCE); F(-6, 0, 1091); F(7, 0, 1091);
    // big top
    const int c = MASTER; rect(c-12, c+12, 0, 8, [&](int x, int h) { B(x, h, stripe(x-c+1)); }); for (int n = 0; n < 7; n++) rect(c-14+2*n, c+14-2*n, 9+n, 9+n, [&](int x, int h) { F(x, h, n == 6 ? 26 : stripe(x-c+1)); B(x, h, 302); }); F(c, 16, 1054); F(c-13, 10, 1090); F(c+13, 10, 1090);
    for (int x : {c-12, c+12}) rect(x, x, 0, 8, [&](int x, int h) { B(x, h, 26); }); rect(c-11, c+11, 8, 8, [&](int x, int h) { B(x, h, x%2 ? 25 : 302); }); rect(c-7, c+7, -1, -1, [&](int x, int h) { F(x, h, 361); }); rect(c-2, c+2, 0, 0, [&](int x, int h) { F(x, h, 26); });
    rect(c-3, c+3, 1, 6, [&](int x, int h) { B(x, h, std::abs(x-c) == 3 || h == 6 ? 26 : 378); }); for (int s : {-1, 1}) { F(c+s*3, 0, 1087); F(c+s*6, 8, CHANDELIER); F(c+s*9, 7, 1055); F(c+s*5, 0, 1074); F(c+s*8, 0, 1046); F(c+s*9, 0, 1046); F(c+s*10, 0, 1111); F(c+s*11, 0, 1111); F(c+s*11, 1, 1111); B(c+s*6, 4, 1021); B(c+s*9, 4, 1021); } F(c, 8, CHANDELIER);
    F(c+7, 0, MUSICBOX); tunes[(GY-1)*WW+SPAWN+c+7] = {3, env.now()};
    // big wheel: rim and spokes behind, cabins to stand on, a beam that lifts you up
    const int wx = -24, wh = 11; rect(wx-9, wx+9, wh-9, wh+9, [&](int x, int h) { const int dx = x-wx, dh = h-wh; const double d = std::hypot(dx, dh); if (std::fabs(d-8) < .55) B(x, h, 25); else if (d < 1.5) B(x, h, 26); else if (d < 8 && (!dx || !dh || std::abs(dx) == std::abs(dh))) B(x, h, 335); });
    rect(0, 0, 0, wh-2, [&](int, int h) { const int w = (wh-h)/2; for (int s : {-1, 1}) if (!bg[(GY-1-h)*WW+SPAWN+wx+s*w]) B(wx+s*w, h, 332); }); const int CAB[] = {302, 303, 304, 307, 308, 309, 317, 330}; for (int k = 0; k < 8; k++) { const int x = wx+int(std::lround(8*std::cos(k*.7854))), h = wh+int(std::lround(8*std::sin(k*.7854))); B(x, h, CAB[k]); B(x, h+1, CAB[k]); rect(x-1, x+1, h-1, h-1, [&](int x, int h) { F(x, h, GOLD_PLATFORM); }); }
    rect(-13, -13, 0, 19, [&](int x, int h) { F(x, h, 1067); }); rect(-15, -14, 10, 10, [&](int x, int h) { F(x, h, GOLD_PLATFORM); }); rect(-21, -14, 18, 18, [&](int x, int h) { F(x, h, GOLD_PLATFORM); }); F(-29, 0, 1112); F(-19, 0, 1112); F(-33, 0, 1091);
    // a stall with prizes
    rect(-11, -7, 0, 2, [&](int x, int h) { B(x, h, 1018); }); rect(-12, -6, 3, 3, [&](int x, int h) { F(x, h, stripe(x*2)); }); F(-11, 0, 1051); F(-10, 0, 1050); F(-9, 0, 1047); F(-8, 0, 1114); F(-7, 0, 1118); F(-9, 2, ROULETTE); F(-11, 2, 1057); F(-7, 2, 1058);
    // pond with a pier
    for (int x = -46; x <= -36; x++) { const int d = std::min({x+47, -35-x, 3}); for (int h = -1; h >= -d; h--) { F(x, h, WATER); B(x, h, 0); } F(x, -d-1, 5); } rect(-41, -35, 1, 1, [&](int x, int h) { F(x, h, PLATFORM); }); F(-34, 0, PLATFORM); F(-41, 2, 1091); F(-47, 0, 1106); F(-48, 0, 1091);
    // bouncy corner
    F(39, 0, 1065); F(40, 0, 1065); rect(42, 44, 4, 4, [&](int x, int h) { F(x, h, 1061); }); rect(37, 39, 7, 7, [&](int x, int h) { F(x, h, 1061); }); rect(42, 45, 10, 10, [&](int x, int h) { F(x, h, 1061); }); F(44, 11, 1114); F(43, 5, 1102); F(43, 0, 1112); F(45, 0, 1106); F(47, 0, 1091);
  }
  bool master(const Player& p) const { return name == "CARNIVAL" && hand && std::hypot(p.x-((SPAWN+MASTER)*T+16), p.y-(GY-1)*T) < T*4; }
  // Five tasks in a row: break blocks, harvest trees, catch fish, defeat cave creatures, bring something. The last one pays with a ring.
  J questJ(const Player& p) const { const auto& q = p.prof->quest; return J::obj({{"t","quest"}, {"stage",q.stage}, {"need",q.need}, {"have",q.stage == 5 ? std::min(q.need, count(p, q.item)) : q.have}, {"item",q.item}, {"done",q.done}}); }
  void task(Player& p, int stage) { auto& q = p.prof->quest; static const int LO[] = {0, 30, 5, 3, 5, 15}, MORE[] = {0, 21, 4, 3, 4, 11}, WANT[] = {3, 5, 6, 7, 14, 15}; q.stage = stage; q.need = LO[stage]+pick(MORE[stage]); q.have = 0; q.item = WANT[pick(6)]; }
  void did(Player& p, int stage) { auto& q = p.prof->quest; if (q.stage != stage || q.have >= q.need) return; q.have++; dirty = true; env.send(p.id, questJ(p)); if (q.have == q.need) say(p, "Task done! Go back to the Ringmaster in CARNIVAL"); }
  void ringmaster(Player& p, const std::string& a) {
    if (!master(p)) return; auto& q = p.prof->quest; const auto party = [&](int n) { cast(J::obj({{"t","party"}, {"x",(SPAWN+MASTER)*T+16}, {"y",(GY-1)*T}, {"n",n}})); }; int won = 0; bool paid = false;
    if (a == "start" && !q.stage) task(p, 1); else if (a == "quit" && q.stage) q.stage = 0;
    else if (a == "turn" && q.stage) { if (q.stage == 5) { if (count(p, q.item) < q.need) return; if (tradeOf(p.id)) return say(p, "Finish the trade first"); take(p, q.item, q.need); } else if (q.have < q.need) return; paid = true;
      if (q.stage < 5) { p.prof->gems = std::min(2000000000, p.prof->gems+q.stage*100); party(1); task(p, q.stage+1); }
      else { std::vector<int> l; for (int k = CLOUD_RING; k <= FORCE_RING; k++) if (!count(p, k)) l.push_back(k); if (l.empty()) p.prof->gems = std::min(2000000000, p.prof->gems+5000); else { won = l[pick(int(l.size()))]; p.prof->inv[won]++; } q.stage = 0; q.done++; party(5); cast(J::obj({{"t","chat"}, {"id",0}, {"name","Ringmaster"}, {"s",won ? p.name+" finished all five acts and won the "+nameOfItem(won)+"!" : p.name+" finished all five acts and won 5,000 gems!"}})); learn(p, 60); }
      bag(p); }
    dirty = true; J m = questJ(p); m.set("talk", true); m.set("won", won); m.set("paid", paid); env.send(p.id, m); }
  // Lakes, and stairs that lead down to the tunnels. Only ground that nobody has built on is touched.
  void wild(int level) {
    auto plain = [](int k) { return !k || k == 1 || k == 2 || k == 11 || k == 12 || k == LAVA || k == BEDROCK; };
    std::vector<int> top(WW, WH); std::vector<char> used(WW, 0); for (int x = 0; x < WW; x++) for (int y = 0; y < WH; y++) { const int k = map[y*WW+x], b = bg[y*WW+x]; if (k && top[x] == WH) top[x] = y; if (!plain(k) || (b && b != CAVE) || trees.count(y*WW+x)) used[x] = 1; }
    auto free = [&](int a, int b) { if (a < 3 || b > WW-4) return false; for (int x = a; x <= b; x++) if (used[x] || std::abs(x-SPAWN) <= level+2 || top[x] > WH-18) return false; return true; };
    for (int n = 0; n < 3; n++) { const int r = 7+pick(5), deep = 8+pick(4); int best = 9, c = -1; for (int t = 0; t < 60; t++) { const int x = pick(WW); if (!free(x-r-4, x+r+4)) continue; const auto [lo, hi] = std::minmax_element(top.begin()+x-r-2, top.begin()+x+r+3); if (*hi-*lo < best) { best = *hi-*lo; c = x; } }
      if (c < 0) continue; const int L = std::max(top[c-r-1], top[c+r+1]);
      for (int x = c-r; x <= c+r; x++) { const double u = (x-c)/(r+.5); const int d = std::max(1, int(std::round(deep*(1-u*u)))); for (int y = 0; y < std::min(WH-2, L+d+3); y++) { const int k = y*WW+x; if (y < L+d) { map[k] = y < L ? 0 : WATER; bg[k] = 0; } else { if (y < L+d+2) map[k] = 5; else if (!map[k]) map[k] = 1; bg[k] = CAVE; } } top[x] = L; used[x] = 1; }
      for (int s : {-1, 1}) { used[c+s*(r+1)] = used[c+s*(r+2)] = 1; for (int x = c+s*(r+1); x > 0 && x < WW-1 && top[x] < top[x-s]-2; x += s) while (top[x] < top[x-s]-2) { map[top[x]*WW+x] = bg[top[x]*WW+x] = 0; top[x]++; } } }
    constexpr int LONG = 26; for (int s : {-1, 1}) for (int t = 0; t < 60; t++) { const int x = SPAWN+s*(level+4+pick(60)); if (!free(std::min(x, x+s*LONG), std::max(x, x+s*LONG))) continue;
      for (int n = 0; n < LONG; n++) { const int X = x+s*n, f = top[x]+n+1; if (f > WH-5) break; for (int y = f-3; y < f; y++) if (y >= 0) map[y*WW+X] = 0; auto& k = map[f*WW+X]; if (f >= top[X] && !k && n > 8) break; if (f >= top[X] && (!k || k == LAVA)) k = 1; used[X] = 1; } break; } }
  int at(int i, int j) const { return i<0||i>=WW||j>=WH ? BEDROCK : j<0 ? 0 : map[j*WW+i]; }

  void join(int id, const std::string& token, const std::string& flag, const std::string& nm, const std::string& door = "", bool hidden = false) {
    if (players.count(id)) return;
    auto& prof = profiles[token]; if (!prof) prof = std::make_shared<Profile>(); prof->seen = env.now(); if (prof->made <= 0) prof->made = prof->seen; prof->name = nm;
    Player p{id, token, nm, flag == "az" ? "az" : "tr", prof, spawnX*T+16.0, (spawnY+1)*T*1.0}; int via = door.empty() ? -1 : findGate(door, token); if (via >= 0) { p.x = via%WW*T+16; p.y = via/WW*T+T; } p.s = J::list({p.x, p.y, 0, 0, 0, 1, "", 0, 0});
    p.hidden = hidden && prof->mod; if (!p.hidden) cast(J::obj({{"t","join"}, {"p", pub(p)}}));
    J m = J::obj({{"t","welcome"}, {"id",id}, {"token",token}, {"name",nm}, {"world",name}, {"mine", !ownerToken.empty() && ownerToken == token}, {"can", mayBuild(token)}, {"size", J::list({WW, WH})}, {"spawn", J::list({spawnX, spawnY})}}), tr = J::arr(), am = J::arr(), dr = J::arr(), pl = J::arr(), a = J::arr(), b = J::arr();
    if (!ownerToken.empty()) m.set("owner", ownerName); if (via >= 0) m.set("at", J::list({p.x, p.y}));
    J gs = J::arr(), ts = J::arr(), ss = J::arr(); for (auto& g : gates) gs.push(gateMsg(g.first)); for (auto& u : tunes) ts.push(tuneMsg(u.first)); for (auto& q : spins) ss.push(J::obj({{"key",q.first}, {"n",q.second.n}})); m.set("gates", gs); m.set("tunes", ts); m.set("spins", ss);
    for (int k : map) a.push(k); for (int k : bg) b.push(k); for (auto& t : trees) tr.push(treeMsg(t.first)); for (auto& q : atms) am.push(atmMsg(q.first)); for (auto& d : drops) dr.push(dropJ(d.second)); for (auto& q : players) if (!q.second.hidden) pl.push(pub(q.second)); m.set("hidden", p.hidden);
    m.set("map", a); m.set("bg", b); m.set("trees", tr); m.set("atms", am); m.set("drops", dr); m.set("players", pl); m.set("inv", bagJ(prof->inv)); m.set("gems", prof->gems); m.set("mod", prof->mod); m.set("lv", prof->lv); m.set("xp", prof->xp); m.set("need", xpNeed(prof->lv)); m.set("wear", wornJ(prof->worn));
    if (name == "CARNIVAL" && hand) m.set("npc", J::list({(SPAWN+MASTER)*T+16, (GY-1)*T})); players.emplace(id, std::move(p)); env.send(id, m); env.send(id, questJ(players.at(id))); dirty = true; for (auto& q : lines) env.send(id, bobMsg(q.first));
    for (auto& f : access) if (f.token == token) f.name = nm;
    if (!ownerToken.empty()) { if (ownerToken == token) ownerName = nm; tellFriends(); }
  }
  void leave(int id) { auto it = players.find(id); if (it == players.end()) return; endTrade(id, it->second.name+" left, trade cancelled"); asks.erase(id); lines.erase(id); sees.erase(id); std::erase_if(asks, [id](auto& a) { return a.second.to == id; }); auto& p = it->second; if (p.prof->blank() && !p.token.starts_with("acc-")) profiles.erase(p.token); players.erase(it); cast(J::obj({{"t","leave"}, {"id",id}})); tellFriends(); }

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
      const Deal* o = nullptr; for (auto& q : env.shop ? *env.shop : firstShop()) if (q.on && m["id"].s == q.id) o = &q; if (!o) return say(p, "The store no longer sells this"); if (m["price"] && m["price"].i(-1) != o->price) return say(p, "The price has just changed, have another look");
      if (p.prof->gems < o->price) return say(p, std::to_string(o->price-p.prof->gems)+" more gems needed");
      std::map<int,int> got; bool lucky = false; const std::string why = deliver(*p.prof, *o, env, got, &lucky); if (!why.empty()) return say(p, why); p.prof->gems -= o->price; wear(p); bag(p);
      if (lucky) say(p, "VERY RARE! You got "+nameOfItem(o->rareItem)+"!"); env.send(id, J::obj({{"t","bought"}, {"got",bagJ(got)}}));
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
    } else if (t == "sell") {
      const int k = m["item"].i(), n = m["n"].i(); if (!m["n"].isInt() || !isFish(k) || n < 1 || count(p, k) < n) return; if (tradeOf(id)) return say(p, "Finish the trade first"); const int pay = item(k)->gem*n; if (p.prof->gems > 2000000000-pay) return; take(p, k, n); p.prof->gems += pay; bag(p); env.send(id, J::obj({{"t","sold"}, {"n",pay}}));
    } else if (t == "smack") { smack(p, m["id"].i());
    } else if (t == "cast") { angle(p, m);
    } else if (t == "hit" || t == "use") {
      if (!m["i"].isInt() || !m["j"].isInt()) return; int i = m["i"].i(), j = m["j"].i(); if (i<0 || i>=WW || j<0 || j>=WH || now < p.cool) return;
      if (std::hypot(i*T+16-p.x, j*T+16-(p.y-15)) > T*3.4) return;
      p.cool = now+150;
      if (t == "hit" && at(i, j) == ROULETTE) { spin(p, j*WW+i); if (!mayBreak(p)) return; }
      if (!mayBreak(p)) { if (now > p.told) { p.told = now+1500; say(p, "This world is locked. Owner: "+ownerName); } return; }
      if (guarded(p, i)) { if (now > p.told) { p.told = now+2500; say(p, "This place is protected. Build past the last lantern on either side, or make your own world!"); } return; }
      if (t == "hit") hit(p, i, j); else use(p, i, j, m["item"].isInt() ? m["item"].i() : 0);
    } else if (t == "look" || t == "gate" || t == "tune" || t == "cook" || t == "empty") { if (!guarded(p, m["i"].i(-999))) fit(p, m); }
    else if (t == "ring") ringmaster(p, m["a"].s);
    else if (t == "clearworld") clearWorld(p);
    else if (t == "access") friends(p, m);
    else if (t == "trade") trade(p, m);
  }
  // Walking into a placed door. Returns where to go when that is another world, "WORLD" or "WORLD:id".
  std::string go(int id, const J& m) {
    auto it = players.find(id); if (it == players.end() || !m["i"].isInt() || !m["j"].isInt()) return ""; Player& p = it->second; const int i = m["i"].i(), j = m["j"].i(); if (i < 0 || i >= WW || j < 0 || j >= WH || map[j*WW+i] != ENTRANCE || env.now() < p.cool || std::hypot(i*T+16-p.x, j*T+16-(p.y-15)) > T*1.6) return "";
    p.cool = env.now()+500; const Gate g = gates[j*WW+i]; if (!g.open && !mayBuild(p.token)) { say(p, "This door is locked"); return ""; } if (g.to.empty()) { say(p, "This door does not lead anywhere yet"); return ""; }
    const size_t c = g.to.find(':'); const std::string w = c == std::string::npos ? "" : g.to.substr(0, c), d = c == std::string::npos ? g.to : g.to.substr(c+1);
    if (!w.empty() && w != name) return g.to; const int key = findGate(d, p.token); if (key >= 0 && key != j*WW+i) { p.x = key%WW*T+16; p.y = key/WW*T+T; env.send(id, J::obj({{"t","tp"}, {"x",p.x}, {"y",p.y}})); return ""; }
    if (w.empty()) say(p, "There is no door with the ID \""+d+"\" in this world"); else if (d.empty()) { p.x = spawnX*T+16; p.y = (spawnY+1)*T; env.send(id, J::obj({{"t","tp"}, {"x",p.x}, {"y",p.y}})); } else say(p, "The destination door was not found"); return ""; }
  // Creatures live in the tunnels, wherever the bare cave wall shows, and only near players.
  bool dark(int i, int j) const { const int k = j*WW+i; return i > 0 && i < WW-1 && j > GY+5 && j < WH-2 && !map[k] && bg[k] == CAVE && !trees.count(k); }
  bool blocked(double x, double y, double w, double h) const { for (int j = fdiv(y-h); j <= fdiv(y-.01); j++) for (int i = fdiv(x-w); i <= fdiv(x+w-.01); i++) if (solid(at(i, j))) return true; return false; }
  void spawn(int kind, double x, double y) { const int id = nextMob++; mobs.emplace(id, Mob{kind, kind ? 3 : 6, x, y}); }
  void lure() {
    for (auto& [id, p] : players) { if (p.hidden || mobs.size() >= 24) continue; int near = 0; for (auto& [n, q] : mobs) near += std::fabs(q.x-p.x) < 24*T && std::fabs(q.y-p.y) < 16*T; if (near >= 5) continue;
      for (int t = 0; t < 14; t++) { const int i = fdiv(p.x)+pick(41)-20, j = fdiv(p.y)+pick(21)-10; if (!dark(i, j)) continue; const int kind = env.rand() < .4; if (!solid(at(i, kind ? j-1 : j+1))) continue; const double x = i*T+16, y = j*T+(kind ? 20 : 32); if (std::any_of(players.begin(), players.end(), [&](auto& q) { return std::hypot(q.second.x-x, q.second.y-y) < 7*T; })) continue; spawn(kind, x, y); break; } } }
  void crawl(double dt, double now) {
    for (auto it = mobs.begin(); it != mobs.end();) { Mob& q = it->second; const Player* to = nullptr; double best = 1e9; for (auto& [id, p] : players) if (!p.hidden) { const double d = std::hypot(p.x-q.x, p.y-q.y); if (d < best) { best = d; to = &p; } }
      const int key = std::clamp(fdiv(q.y-10), 0, WH-1)*WW+std::clamp(fdiv(q.x), 0, WW-1); if (!to || best > 36*T || !bg[key]) { it = mobs.erase(it); continue; }   // too far from everyone, or out in the sun
      const bool hunt = best < 9*T && to->s.a[6].s != "death"; if (q.turn < now) { q.turn = now+900+env.rand()*2200; q.dir = pick(3)-1; } const double w = q.kind ? 9 : 8, h = q.kind ? 10 : 28, dx = to->x-q.x;
      if (now > q.stun) { if (!q.kind) { const int d = hunt ? std::fabs(dx) < 5 ? 0 : dx > 0 ? 1 : -1 : q.dir; q.vx = d*(hunt ? 62 : 28); if (d) q.face = d > 0; if (d && q.ground && blocked(q.x+d*4, q.y, w, h)) { q.vy = -345; if (!hunt && env.rand() < .3) q.dir = -q.dir; } }
        else { const double ty = hunt ? to->y-14 : q.y+std::sin(now/420+it->first)*26, tx = hunt ? to->x : q.x+q.dir*60, l = std::max(1., std::hypot(tx-q.x, ty-q.y)), v = hunt ? 92 : 46; q.vx += ((tx-q.x)/l*v-q.vx)*std::min(1., dt*5); q.vy += ((ty-q.y)/l*v+std::sin(now/160+it->first)*34-q.vy)*std::min(1., dt*5); if (std::fabs(q.vx) > 6) q.face = q.vx > 0; } }
      if (!q.kind) q.vy = std::min(440., q.vy+1000*dt); q.ground = false; const int n = std::max(1, int(std::ceil(std::max(std::fabs(q.vx), std::fabs(q.vy))*dt/6))); double sx = q.vx*dt/n, sy = q.vy*dt/n;
      for (int k = 0; k < n; k++) { if (sx && blocked(q.x+sx, q.y, w, h)) { sx = 0; if (q.kind) { q.vx = -q.vx*.5; q.dir = -q.dir; } } q.x += sx; if (sy && blocked(q.x, q.y+sy, w, h)) { if (sy > 0) { q.ground = true; if (!q.kind) q.y = std::floor((q.y+sy)/T)*T; } q.vy = 0; sy = 0; } q.y += sy; }
      if (q.y > WH*T) { it = mobs.erase(it); continue; } ++it; }
    if ((beat = !beat)) for (auto& [id, p] : players) { J l = J::arr(); for (auto& [n, q] : mobs) if (std::fabs(q.x-p.x) < 30*T && std::fabs(q.y-p.y) < 24*T) l.push(J::list({n, q.kind, std::round(q.x), std::round(q.y), int(q.face), q.hp})); if (l.a.empty() && !sees.count(id)) continue; if (l.a.empty()) sees.erase(id); else sees.insert(id); env.send(id, J::obj({{"t","mobs"}, {"l",l}})); } }
  static int strength(const Player& p) { auto h = p.prof->worn.find("hand"); return (h == p.prof->worn.end() ? 1 : itemPower(h->second))+ringed(p, FORCE_RING); }
  static bool ringed(const Player& p, int k) { auto h = p.prof->worn.find("ring"); return h != p.prof->worn.end() && h->second == k; }
  void smack(Player& p, int n) {
    const double now = env.now(); auto it = mobs.find(n); if (it == mobs.end() || now < p.cool || std::hypot(it->second.x-p.x, it->second.y-p.y) > T*3.4) return; p.cool = now+150; Mob& q = it->second; q.hp -= strength(p); q.stun = now+260; q.vx = q.x < p.x ? -150 : 150; q.vy = q.kind ? -60 : -170;
    if (q.hp > 0) return cast(J::obj({{"t","smack"}, {"id",n}, {"hp",q.hp}})); const Mob d = q; mobs.erase(it); cast(J::obj({{"t","slain"}, {"id",n}, {"kind",d.kind}, {"x",std::round(d.x)}, {"y",std::round(d.y)}, {"by",p.id}}));
    const int i = std::clamp(fdiv(d.x), 0, WW-1), j = std::clamp(fdiv(d.y-10), 0, WH-1); drop(i, j, GEM, d.kind ? 1+pick(5) : 3+pick(7)); if (env.rand() < .08) drop(i, j, SEED+BLOCK+1+pick(100), 1); learn(p, d.kind ? 2 : 4); did(p, 4); }
  // A rod in the hand and a click on water casts; the next click pulls the line in, and only pays while a fish bites.
  J bobMsg(int id) { auto l = lines.find(id); return l == lines.end() ? J::obj({{"t","bob"}, {"id",id}, {"s",0}}) : J::obj({{"t","bob"}, {"id",id}, {"key",l->second.key}, {"s",l->second.until > 0 ? 2 : 1}}); }
  void reel(int id) { if (lines.erase(id)) cast(bobMsg(id)); }
  double bite() { return env.now()+3000+env.rand()*7000; }
  bool rod(const Player& p) const { auto h = p.prof->worn.find("hand"); return h != p.prof->worn.end() && h->second == ROD; }
  void angle(Player& p, const J& m) {
    const double now = env.now(); if (now < p.cool) return; p.cool = now+250;
    if (auto l = lines.find(p.id); l != lines.end()) { const bool got = l->second.until > now; reel(p.id); if (!got) return say(p, "Too early! Wait until the float dips");
      static const double C[] = {.12, .5, .74, .88, .96, 1}; const double q = env.rand(); int k = 0; while (k < 5 && q >= C[k]) k++; k += FISH; if (count(p, k) >= MAX) return say(p, "Your inventory is full"); p.prof->inv[k]++; bag(p); cast(J::obj({{"t","catch"}, {"id",p.id}, {"item",k}})); did(p, 3); return learn(p, k == FISH ? 1 : 3+item(k)->gem/10); }
    if (!m["i"].isInt() || !m["j"].isInt() || !rod(p)) return; const int i = m["i"].i(); int j = m["j"].i(); if (i < 0 || i >= WW || j < 0 || j >= WH || map[j*WW+i] != WATER || std::hypot(i*T+16-p.x, j*T+16-(p.y-15)) > T*6) return; while (j > 0 && map[(j-1)*WW+i] == WATER) j--;
    lines[p.id] = {j*WW+i, bite()}; cast(bobMsg(p.id)); }
  // call about 15 times a second
  void tick() {
    { const double t = env.now(), dt = std::clamp((t-mobT)/1000, 0., .1); mobT = t; if (WW != OLD_W) { if (t > spawnT) { spawnT = t+2500; lure(); } if (!mobs.empty() || !sees.empty()) crawl(dt, t); }
      std::vector<int> out; for (auto& [id, l] : lines) { const Player& p = players.at(id); if (!rod(p) || map[l.key] != WATER || std::hypot(l.key%WW*T+16-p.x, l.key/WW*T+16-p.y) > T*8) out.push_back(id); else if (l.until > 0 && t > l.until) { l.until = 0; l.bite = bite(); cast(bobMsg(id)); } else if (!l.until && t > l.bite) { l.until = t+1400; cast(bobMsg(id)); } } for (int id : out) reel(id); }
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
  static int packed(const J& v) { return v.t == J::Str ? !v.s.empty() && v.s[0] == '~' ? int(v.s.size()/2) : int(v.s.size()) : v.t == J::Arr ? int(v.a.size()) : 0; }
 private:
  static bool unpack(const J& v, Map& out, int want = 0) { if (!want) want = WW*WH; if (packed(v) != want) return false; auto num = [](char c) { return c >= 'a' ? c-'a'+10 : c >= 'A' ? c-'A'+36 : c-'0'; }; if (v.t == J::Str && !v.s.empty() && v.s[0] == '~') { out.clear(); for (size_t i = 1; i+1 < v.s.size(); i += 2) out.push_back(num(v.s[i])*62+num(v.s[i+1])); } else if (v.t == J::Str) { out.clear(); for (char c : v.s) out.push_back(num(c)); } else { out.clear(); for (auto& c : v.a) out.push_back(c.i()); } for (auto& k : out) if (k && (!item(k) || isGear(k) || isFish(k))) k = 0; return true; }
  // one letter for every tile, or "~" and two letters each when newer blocks are in use
  static std::string pack(const Map& m) { auto put = [](int k) { return char(k < 10 ? '0'+k : k < 36 ? 'a'+k-10 : 'A'+k-36); }; const bool wide = std::any_of(m.begin(), m.end(), [](int k) { return k > 61; }); std::string s = wide ? "~" : ""; for (int k : m) { if (wide) s += put(k/62); s += put(k%62); } return s; }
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
    if (!tree && !I.grow && !I.lock && k != ATM && !isDecorBlock(k)) { if (k != BEDROCK) return; if (!p.prof->mod) return say(p, "Bedrock cannot be broken"); if (key == (spawnY+1)*WW+spawnX) return say(p, "The block under the entrance has to stay"); }
    if (!tree && !wall && trees.count(key-WW)) return say(p, "Remove the tree on top first");
    if (!tree && !wall && I.lock && !ownerToken.empty() && ownerToken != p.token) return say(p, "Only the owner can remove the lock");
    if (tree && tr->second.end <= now) { int n = tr->second.n; trees.erase(tr); cast(J::obj({{"t","tree"}, {"key",key}, {"k",0}, {"by",p.id}, {"harvest",k}})); drop(i, j, k, n); if (env.rand() < .3) drop(i, j, SEED+k, 1); gems(i, j, I.gem+5, .9); dirty = true; did(p, 2); return learn(p, 3+I.gem/20); }
    if (!tree && !wall && k == ATM && mayBuild(p.token)) {   // a moderator does not empty other people's machines
      auto atIt = atms.find(key); if (atIt == atms.end()) atIt = atms.emplace(key, now+ATM_CD).first;
      if (atIt->second <= now) { atIt->second = now+ATM_CD; dmg.erase(key); dirty = touched = true; cast(atmMsg(key)); drop(i, j, GEM, ATM_GEMS); say(p, "The ATM paid out 560 gems!"); return; }
    }
    auto old = dmg.find(key); const int power = strength(p), n = (old != dmg.end() && now-old->second.at < 4000 ? old->second.n : 0)+power, hp = tree ? 4 : k == BEDROCK ? 8 : I.hp;
    if (n < hp) { dmg[key] = {n, now}; return cast(J::obj({{"t","dmg"}, {"key",key}, {"n",n}, {"hp",hp}, {"k",k}, {"by",p.id}})); }
    dmg.erase(key); dirty = touched = true; if (!tree) { did(p, 1); if (ringed(p, FORTUNE_RING) && env.rand() < .25) drop(i, j, GEM, 1+pick(3)); }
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
    if (sheetBomb(k)) return blast(i, j, k == SHEET_SETS[14].items[0] ? 1 : 2);
    if (isDecorBlock(k)) return drop(i, j, k, 1);
    if (I.lock) { ownerToken.clear(); ownerName.clear(); access.clear(); tellOwner(); return drop(i, j, k, 1); }
    if (env.rand() < .27) drop(i, j, SEED+k, 1);
    if (env.rand() < .25) drop(i, j, k, 1);
    if (k == SUGARCANE || k == CHANDELIER) { if (env.rand() < .95) drop(i, j, GEM, std::max(1, I.gem/2)+pick(std::max(1, I.gem/2))); }
    else gems(i, j, I.gem, .85);
    learn(p, 1+I.gem/40);
  }
 public:
  // a bomb takes the blocks around it along; locks, doors and bedrock hold. In START, which is everyone's, it only makes noise
  void blast(int i, int j, int r) {
    cast(J::obj({{"t","boom"}, {"key",j*WW+i}, {"r",r}})); if (ours(name)) return;
    for (int y = std::max(0, j-r); y <= std::min(WH-1, j+r); y++) for (int x = std::max(0, i-r); x <= std::min(WW-1, i+r); x++) { const int key = y*WW+x, k = map[key]; if (std::hypot(x-i, y-j) > r+.5) continue;
      if (trees.erase(key)) { dmg.erase(key); cast(treeMsg(key)); } if (!k || k == BEDROCK || k == DOOR || k == ENTRANCE || k == ATM || k == FURNACE || k == WATER || (item(k) && item(k)->lock)) continue;
      map[key] = 0; dmg.erase(key); tunes.erase(key); spins.erase(key); touched = true; cast(J::obj({{"t","tile"}, {"key",key}, {"k",0}})); }
    for (int x = std::max(0, i-r); x <= std::min(WW-1, i+r); x++) resettle(x); }
 private:
  void clearWorld(Player& p) {
    if (!count(p, WORLD_CLEARER)) return;
    if (ours(name)) return say(p, name+" cannot be cleared");
    if (ownerToken.empty()) return say(p, "Lock this world with a World Lock first");
    if (ownerToken != p.token) return say(p, "Only the world owner can clear this world");
    for (int k = 0; k < WW*WH; k++) {
      const int fg = map[k];
      const bool keep = fg == BEDROCK || fg == DOOR || (item(fg) && item(fg)->lock);
      if (!keep) map[k] = 0;
      bg[k] = 0;
    }
    map[spawnY*WW+spawnX] = DOOR; map[(spawnY+1)*WW+spawnX] = BEDROCK;
    trees.clear(); atms.clear(); gates.clear(); tunes.clear(); spins.clear(); dmg.clear(); lines.clear();
    for (int i = 0; i < WW; i++) resettle(i);
    take(p, WORLD_CLEARER, 1); bag(p); touched = dirty = true;
    J dr = J::arr(), a = J::arr(), b = J::arr(); for (int q : map) a.push(q); for (int q : bg) b.push(q); for (auto& [id, d] : drops) dr.push(dropJ(d));
    cast(J::obj({{"t","sync"}, {"map",a}, {"bg",b}, {"drops",dr}}));
    say(p, "World cleared!");
  }
  void use(Player& p, int i, int j, int it) {
    if (!isItem(it) || !count(p, it) || isGear(it) || isFish(it)) return; const int key = j*WW+i; const double now = env.now(); auto tr = trees.find(key); auto spend = [&] { take(p, it, 1); bag(p); };
    if (it == WORLD_CLEARER) { return clearWorld(p); }
    if (it == DOOR_MOVER) {
      if (ours(name)) return say(p, "Cannot move the Main Door in "+name);
      if (ownerToken.empty()) return say(p, "Lock this world with a World Lock first");
      if (ownerToken != p.token) return say(p, "Only the world owner can move the Main Door");
      if (j < 0 || j >= WH - 2) return say(p, "Place the Main Door higher up");
      if (i == spawnX && j == spawnY) return;
      if (map[key] || tr != trees.end()) return say(p, "Clear the destination tile first");
      const int newBed = (j+1)*WW+i; const int bk = map[newBed];
      if (bk == DOOR || bk == ENTRANCE || bk == ATM || trees.count(newBed) || (item(bk) && item(bk)->lock)) return say(p, "Cannot place Main Door above a lock or special block");
      const int oldK = spawnY*WW+spawnX, oldBed = (spawnY+1)*WW+spawnX;
      if (map[oldK] == DOOR) { map[oldK] = 0; dmg.erase(oldK); cast(J::obj({{"t","tile"}, {"key",oldK}, {"k",0}})); }
      if (spawnY+1 < WH - 2 && map[oldBed] == BEDROCK) { map[oldBed] = 0; dmg.erase(oldBed); cast(J::obj({{"t","tile"}, {"key",oldBed}, {"k",0}})); resettle(spawnX); }
      trees.erase(key); gates.erase(key); atms.erase(key);
      map[key] = DOOR; dmg.erase(key); cast(J::obj({{"t","tile"}, {"key",key}, {"k",DOOR}}));
      map[newBed] = BEDROCK; dmg.erase(newBed); cast(J::obj({{"t","tile"}, {"key",newBed}, {"k",BEDROCK}}));
      spawnX = i; spawnY = j; touched = dirty = true;
      cast(J::obj({{"t","spawn"}, {"x",spawnX}, {"y",spawnY}}));
      say(p, "Main Door moved!");
      return spend();
    }
    if (isSeed(it)) { const int k = it-SEED;
      if (tr != trees.end()) { Tree& t = tr->second;
        if (t.end <= now) return say(p, "This tree is fully grown, harvest it first"); if (t.mixed) return say(p, "This tree has already been spliced");
        const int r = mix(t.k, k); if (!r) return say(p, t.k == k ? "Splice it with a different seed" : "These two seeds do not splice");
        t = {r, now+item(r)->grow*1000., t.n, true}; say(p, std::string("Spliced: ")+item(r)->name+" Tree!");
      } else { if (map[key]) return; if (!solid(at(i, j+1))) return say(p, "Seeds are planted on top of a block"); trees[key] = {k, now+item(k)->grow*1000., 2+pick(4), false}; }
      touched = true; cast(treeMsg(key)); return spend(); }
    const Item& I = *item(it); if (map[key] || tr != trees.end() || (I.bg && bg[key])) return;
    if (I.lock && ours(name)) return say(p, name+" is open to everyone and cannot be locked. Create your own world!");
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
  std::vector<Deal> shop = firstShop(); bool ownShop = false; int shopVer = 4;   // ownShop = the admin changed it, so it is saved
  Hub(Env e, const J& save = J()) : env(std::move(e)) {
    env.shop = &shop; if (save["shop"].t == J::Arr) { ownShop = true; shop.clear(); for (auto& q : save["shop"].a) { Deal d; if (dealOf(q, d).empty() && !dealAt(q["id"].s)) { d.id = q["id"].s; shop.push_back(d); } } if (save["shopVer"].i() < shopVer) for (auto& f : firstShop()) if (!dealAt(f.id)) shop.push_back(f); }
    for (auto& [t, v] : save["profiles"].o) { auto p = std::make_shared<Profile>(); p->gems = v["gems"].i(); p->seen = v["seen"].num(); p->lv = std::clamp(v["lv"].i(1), 1, 1000); p->xp = std::max(0, v["xp"].i()); p->name = v["name"].s; p->made = v["made"].num(); if (p->made <= 0) p->made = p->seen; p->played = v["played"].num(); p->nick = World::clean(v["nick"].s, 20); p->mod = v["mod"].yes(); p->mute = v["mute"].num(); if (const auto& q = v["quest"].a; q.size() == 5) p->quest = {std::clamp(q[0].i(), 0, 5), std::max(1, q[1].i()), std::max(0, q[2].i()), item(q[3].i()) ? q[3].i() : 3, std::max(0, q[4].i())}; for (auto& [k, n] : v["inv"].o) { int id = atoi(k.c_str()); if (isItem(id) && n.i() > 0) p->inv[id] = std::min(MAX, n.i()); } for (auto& [k, n] : v["worn"].o) if (isGear(n.i()) && isItem(n.i()) && k == item(n.i())->wear) p->worn[k] = n.i(); profiles[t] = p; }
    for (auto& [n, v] : save["accounts"].o) if (isAcc(v["token"].s)) { Account a{v["name"].s, v["token"].s, v["salt"].s, v["hash"].s, {}}; for (auto& [h, t] : v["open"].o) a.open[h] = t.num(); accounts[n] = a; }
    for (auto& [t, v] : save["paid"].o) paid[t] = v.num(); for (auto& [t, v] : save["orders"].o) orders[t] = {v["who"].s, v["gems"].i(), v["cents"].i(), v["done"].yes(), v["at"].num()}; for (auto& q : save["log"].a) log.push_back(q);
    // a START or CARNIVAL from before these were built by hand is kept as OLDSTART or OLDCARNIVAL
    if (save["worlds"]) for (auto& [n, w] : save["worlds"].o) { const bool old = ours(n) && WW != OLD_W && !w["hand"].yes(); if (old && save["worlds"][("OLD"+n).c_str()]) continue; const std::string at = old ? "OLD"+n : n; worlds[at] = std::make_unique<World>(env, profiles, at, w); changed |= old; } else if (save["map"]) { const std::string at = WW != OLD_W ? "OLDSTART" : "START"; worlds[at] = std::make_unique<World>(env, profiles, at, save); changed = true; }
  }
  Hub(const Hub&) = delete;
  bool dirty() const { if (changed) return true; for (auto& w : worlds) if (w.second->dirty) return true; return false; }
  void saved() { changed = false; for (auto& w : worlds) w.second->dirty = false; }
  J save() const { J p = J::obj(), w = J::obj(); for (auto& [t, v] : profiles) p.o.push_back({t, J::obj({{"inv",bagJ(v->inv)}, {"gems",v->gems}, {"seen",v->seen}, {"worn",wornJ(v->worn)}, {"lv",v->lv}, {"xp",v->xp}, {"made",v->made}, {"played",playedOf(t)}, {"name",v->name}, {"nick",v->nick}, {"mod",v->mod}, {"mute",v->mute}, {"quest",J::list({v->quest.stage, v->quest.need, v->quest.have, v->quest.item, v->quest.done})}})}); for (auto& [n, v] : worlds) if (v->touched) w.o.push_back({n, v->save()}); J d = J::obj(); for (auto& [t, v] : paid) d.o.push_back({t, v}); J all = J::obj(), sp = J::arr(); if (ownShop) { for (auto& q : shop) sp.push(dealJ(q)); } J r = J::obj(); for (auto& [t, v] : orders) r.o.push_back({t, J::obj({{"who",v.token}, {"gems",v.gems}, {"cents",v.cents}, {"done",v.done}, {"at",v.at}})}); all = J::obj({{"profiles",p}, {"worlds",w}, {"paid",d}, {"orders",r}, {"log",[&] { J l = J::arr(); for (auto& q : log) l.push(q); return l; }()}}); if (ownShop) { all.set("shop", sp); all.set("shopVer", shopVer); } J ac = J::obj(); for (auto& [n, a] : accounts) { J o = J::obj(); for (auto& [h, t] : a.open) o.o.push_back({h, t}); ac.o.push_back({n, J::obj({{"name",a.name}, {"token",a.token}, {"salt",a.salt}, {"hash",a.hash}, {"open",o}})}); } if (!accounts.empty()) all.set("accounts", ac); return all; }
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
  static bool isAcc(const std::string& token) { return token.rfind("acc-", 0) == 0; }
  // Names and passwords, for players without Steam. Only salted hashes are kept, of passwords and of sessions alike.
  struct Account { std::string name, token, salt, hash; std::map<std::string, double> open; }; std::map<std::string, Account> accounts; bool signUps = false;   // signUps = this server offers accounts
  static constexpr double STAY = 90*864e5;
  static std::string badName(const std::string& n) { if (n.size() < 3 || n.size() > 16) return "Names have 3 to 16 characters"; for (char c : n) if (!((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9'))) return "Names can only use letters and numbers"; for (const char* w : {"guest", "admin", "moderator", "system", "alidev", "bonkworlds"}) if (low(n).rfind(w, 0) == 0) return "This name is reserved"; return ""; }
  Account* accountOf(const std::string& name) { auto a = accounts.find(low(name)); return a == accounts.end() ? nullptr : &a->second; }
  Account* sessionOf(const std::string& s) { if (s.size() != 64) return nullptr; const std::string h = sha::hex(sha::raw(s)); for (auto& [n, a] : accounts) if (auto o = a.open.find(h); o != a.open.end()) return o->second > env.now() ? &a : nullptr; return nullptr; }
  // a new account takes over what its owner did as a guest
  std::string signUp(int id, const std::string& name, const std::string& salt, const std::string& hash) { if (!conns.count(id)) return "Connection lost"; if (const std::string why = badName(name); !why.empty()) return why; if (accountOf(name)) return "This name is already taken"; Account a{name, "acc-"+newToken(), salt, hash, {}}; accounts[low(name)] = a; become(id, accounts[low(name)], true); return ""; }
  void signIn(int id, const std::string& name) { if (Account* a = accountOf(name); a && conns.count(id)) become(id, *a, false); }
  void signOut(int id, const J& m) { auto c = conns.find(id); if (c == conns.end() || !isAcc(c->second.token)) return; const std::string h = sha::hex(sha::raw(m["session"].s)), flag = c->second.flag; for (auto& [n, a] : accounts) if (a.token == c->second.token) a.open.erase(h); changed = true; leave(id); hello(id, J::obj({{"token",m["token"].s}, {"flag",flag}})); }
  // steam = account number that Steam itself has confirmed; then the profile belongs to that account and carries its name
  void hello(int id, const J& m, const std::string& steam = "", const std::string& nick = "", const Account* acc = nullptr) {
    if (conns.count(id)) return; std::string token = m["token"].s; if (isSteam(token) || isAcc(token)) token.clear();   // nobody gets into an account by naming it
    if (steam.empty() && !acc && signUps && !m["session"].s.empty()) { acc = sessionOf(m["session"].s); if (!acc) env.send(id, J::obj({{"t","auth"}, {"gone",true}})); }
    if (!steam.empty() || acc) { const std::string old = token; token = acc ? acc->token : "steam-"+steam; for (auto& c : conns) if (c.second.token == token) { const int gone = c.first; env.send(gone, J::obj({{"t","msg"}, {"s","You signed in somewhere else"}})); leave(gone); break; }
      // what was earned as a guest on this machine moves into the account the first time
      if (!acc && !profiles.count(token)) adopt(old, token); }
    // the same game coming back (dropped line, or restarted for an update) replaces its old connection
    else if (m["back"].yes() && goodToken(token)) for (auto& c : conns) if (c.second.token == token) { const int gone = c.first; leave(gone); break; }
    std::set<std::string> names; bool taken = false; for (auto& c : conns) { names.insert(c.second.name); taken |= c.second.token == token; }
    static auto guestNick = [](const std::string& s) -> std::string {
      std::string k = World::clean(s, 16); std::string l = low(k);
      for (const char* w : {"admin", "moderator", "system", "alidev", "bonkworlds"}) if (l.rfind(w, 0) == 0) return "";
      return k;
    };
    if (taken || !goodToken(token)) token = newToken(); const std::string gCalled = guestNick(nick.empty() ? m["nick"].s : nick); const std::string called = acc ? acc->name : steam.empty() ? (gCalled.empty() ? "Guest" : gCalled) : World::clean(nick, 20); std::string base = called; if (base.empty()) base = "Player"; auto own = profiles.find(token); if (own != profiles.end() && !own->second->nick.empty()) base = own->second->nick; std::string name = base; for (int n = 2; names.count(name); n++) name = base+std::to_string(n);
    std::string real = called; if (real.empty()) real = "Player"; conns[id] = {token, name, m["flag"].s, nullptr, real, env.now()}; J o = J::obj({{"t","hello"}, {"token",steam.empty() && !acc ? token : ""}, {"name",name}, {"steam",!steam.empty()}, {"acc",acc ? acc->name : ""}, {"accounts",signUps}}); auto p = profiles.find(token); const Profile q = p == profiles.end() ? Profile() : *p->second; o.set("mod", q.mod); o.set("lv", q.lv); o.set("xp", q.xp); o.set("need", xpNeed(q.lv)); o.set("gems", q.gems);
    env.send(id, o); env.send(id, catalogJ(shop)); if (adGems > 0) env.send(id, J::obj({{"t","ad"}, {"id",adId(token)}, {"n",adGems}})); return lobby(id); }
  void setNick(int id, const J& m) {
    auto it = conns.find(id); if (it == conns.end()) return; Conn& c = it->second;
    if (isSteam(c.token) || isAcc(c.token) || c.world) return;
    auto p = profiles.find(c.token); if (p != profiles.end() && !p->second->nick.empty()) return;
    std::string base = World::clean(m["name"].s, 16); std::string l = low(base);
    for (const char* w : {"admin", "moderator", "system", "alidev", "bonkworlds"}) if (l.rfind(w, 0) == 0) base.clear();
    if (base.empty()) base = "Guest";
    std::set<std::string> names; for (auto& q : conns) if (q.first != id) names.insert(q.second.name);
    std::string name = base; for (int n = 2; names.count(name); n++) name = base+std::to_string(n);
    c.name = name; c.real = base; env.send(id, J::obj({{"t","nick"}, {"name",name}}));
  }
  // Gem packs paid through Steam. An order is written down before Steam hears of it and pays out once.
  std::string order(int id, const Pack& k) { auto c = conns.find(id); if (c == conns.end() || !isSteam(c->second.token)) return ""; const double now = env.now(); std::erase_if(orders, [&](auto& o) { return !o.second.done && now-o.second.at > 7*864e5; }); int open = 0; for (auto& o : orders) open += !o.second.done && o.second.token == c->second.token && now-o.second.at < 36e5; if (open >= 5) return "";
    static std::random_device rd; std::string n; do n = std::to_string((uint64_t(rd() & 0x7fffffff)<<32 | rd()) | 1); while (orders.count(n)); orders[n] = {c->second.token, k.gems, k.cents, false, now}; changed = true; return n; }
  bool payOrder(const std::string& n) { auto o = orders.find(n); if (o == orders.end() || o->second.done) return false; o->second.done = changed = true; auto& p = profiles[o->second.token]; if (!p) p = std::make_shared<Profile>(); p->gems += o->second.gems; for (auto& [id, c] : conns) if (c.token == o->second.token) env.send(id, J::obj({{"t","packpaid"}, {"n",o->second.gems}, {"gems",p->gems}})); return true; }
  void dropOrder(const std::string& n) { auto o = orders.find(n); if (o != orders.end() && !o->second.done) { orders.erase(o); changed = true; } }
  void handle(int id, const J& m) {
    const std::string& t = m["t"].s; auto it = conns.find(id);
    if (t == "hi") return hello(id, m);
    if (it == conns.end()) return; Conn& c = it->second;
    if (t == "nick") return setNick(id, m);
    if (t == "enter") return enter(id, m["w"].s, "");
    if (t == "go") { if (!c.world) return; const std::string to = c.world->go(id, m); if (to.empty()) return; const size_t q = to.find(':'); return enter(id, to.substr(0, q), to.substr(q+1)); }
    if (t == "exit" || t == "lobby") { if (t == "exit") out(id); return lobby(id); }
    if (t == "me") { auto p = profiles.find(c.token); return env.send(id, J::obj({{"t","me"}, {"played",playedOf(c.token)}, {"age",p == profiles.end() ? 0. : env.now()-p->second->made}, {"mute",p == profiles.end() ? 0. : std::max(0., p->second->mute-env.now())}})); }
    if (t == "mod") return police(id, m);
    if (t == "logout") return signOut(id, m);
    if (t == "flag") c.flag = m["flag"].s;
    if (c.world) c.world->handle(id, m);
  }
  static std::string low(std::string s) { for (char& c : s) if (c >= 'A' && c <= 'Z') c += 32; return s; }
 private:
  void adopt(const std::string& old, const std::string& token) {
    auto g = goodToken(old) ? profiles.find(old) : profiles.end(); if (g == profiles.end() || std::any_of(conns.begin(), conns.end(), [&](auto& c) { return c.second.token == old; })) return;
    profiles[token] = g->second; profiles.erase(old); for (auto& [n, w] : worlds) { if (w->ownerToken == old) { w->ownerToken = token; w->touched = true; } for (auto& f : w->access) if (f.token == old) { f.token = token; w->touched = true; } } changed = true; }
  void become(int id, Account& a, bool fresh) {
    const Conn was = conns.at(id); leave(id); if (fresh) { adopt(was.token, a.token); auto& p = profileOf(a.token); p.name = a.name; p.seen = env.now(); if (p.made <= 0) p.made = p.seen; } const std::string s = newToken()+newToken(); std::erase_if(a.open, [&](auto& o) { return o.second < env.now(); }); while (a.open.size() >= 5) a.open.erase(std::min_element(a.open.begin(), a.open.end(), [](auto& x, auto& y) { return x.second < y.second; })); a.open[sha::hex(sha::raw(s))] = env.now()+STAY; changed = true;
    hello(id, J::obj({{"token",""}, {"flag",was.flag}}), "", "", &a); env.send(id, J::obj({{"t","auth"}, {"ok",true}, {"session",s}, {"name",a.name}, {"fresh",fresh}})); }
  static std::string keyOf(const std::string& token) { return sha::hex(sha::raw("admin:"+token)).substr(0, 24); }
  std::string tokenOf(const std::string& key) const { if (key.size() == 24) { for (auto& [t, p] : profiles) if (keyOf(t) == key) return t; for (auto& [n, c] : conns) if (keyOf(c.token) == key) return c.token; } return ""; }
  Profile& profileOf(const std::string& token) { auto& p = profiles[token]; if (!p) p = std::make_shared<Profile>(); return *p; }
  int connOf(const std::string& token) const { for (auto& [n, c] : conns) if (c.token == token) return n; return 0; }
  std::string nameOf(const std::string& token) const { if (const int n = connOf(token)) return conns.at(n).name; auto p = profiles.find(token); return p == profiles.end() || (p->second->nick.empty() && p->second->name.empty()) ? "Guest" : p->second->nick.empty() ? p->second->name : p->second->nick; }
  void note(const std::string& s) { log.insert(log.begin(), J::obj({{"at",env.now()}, {"s",s}})); if (log.size() > 200) log.resize(200); changed = true; }
  // shows a player at once what the admin changed
  void show(const std::string& token) { changed = true; const int id = connOf(token); if (!id) return; Conn& c = conns.at(id); const Profile& p = profileOf(token); if (c.world) c.world->refresh(id); else env.send(id, J::obj({{"t","inv"}, {"inv",bagJ(p.inv)}, {"gems",p.gems}, {"lv",p.lv}, {"xp",p.xp}, {"need",xpNeed(p.lv)}})); }
  J rowOf(const std::string& token) const { auto it = profiles.find(token); const Profile p = it == profiles.end() ? Profile() : *it->second; const int id = connOf(token); return J::obj({{"key",keyOf(token)}, {"name",nameOf(token)}, {"on",id != 0}, {"world",id && conns.at(id).world ? conns.at(id).world->name : ""}, {"lv",p.lv}, {"xp",p.xp}, {"need",xpNeed(p.lv)}, {"gems",p.gems}, {"seen",p.seen}, {"mod",p.mod}, {"steam",isSteam(token) ? token.substr(6) : ""}, {"acc",isAcc(token)}}); }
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
  J adminMeta() const { J i = J::arr(), k = J::arr(); for (auto* I : allItems()) { const Item& q = *I; if (isItem(q.id)) i.push(J::obj({{"id",q.id}, {"name",q.name}, {"wear",q.wear != nullptr}})); if (!isGear(q.id) && isItem(SEED+q.id)) i.push(J::obj({{"id",SEED+q.id}, {"name",std::string(q.name)+" Seed"}, {"wear",false}})); } std::sort(i.a.begin(), i.a.end(), [](const J& a, const J& b) { return a["name"].s < b["name"].s; });
    for (auto& q : PACKS) k.push(J::obj({{"id",q.id}, {"name",std::string(q.name)+": "+std::to_string(q.gems)+" gem"}})); for (auto& q : shop) k.push(J::obj({{"id",q.id}, {"name",(q.single() && q.items[0].second > 1 ? std::to_string(q.items[0].second)+"x " : "")+q.name()+(q.on ? "" : " (satışta değil)")}})); return J::obj({{"items",i}, {"packs",k}}); }
  // ---- the store; whatever changes is shown to everyone at once ----
  Deal* dealAt(const std::string& id) { for (auto& d : shop) if (d.id == id) return &d; return nullptr; }
  static std::string dealOf(const J& q, Deal& d) {
    static const std::set<std::string> CATS = {"farm","block","pack","lock","hair","wear","one","pet","fun"}; auto whole = [&](const char* k, int lo, int hi, int& out) { const J& v = q[k]; if (!v.isInt() || v.i() < lo || v.i() > hi) return false; out = v.i(); return true; };
    if (q.t != J::Obj || q["title"].t != J::Str || q["info"].t != J::Str) return "Geçersiz istek"; d.title = World::clean(q["title"].s, 30); d.info = World::clean(q["info"].s, 200); d.cat = q["cat"].s; if (!CATS.count(d.cat)) return "Raf geçersiz"; if (!whole("price", 1, 2000000000, d.price)) return "Fiyat 1 ile 2 milyar gem arasında olmalı"; if (!whole("seeds", 0, MAX, d.seeds)) return "Rastgele tohum 0 ile 200 arasında olmalı";
    if (q["items"].t != J::Arr || q["items"].a.size() > 10) return "Bir pakette en fazla 10 çeşit eşya olabilir"; d.items.clear(); for (auto& v : q["items"].a) { if (v.a.size() != 2 || !v.a[0].isInt() || !isItem(v.a[0].i())) return "Eşya geçersiz"; if (!v.a[1].isInt() || v.a[1].i() < 1 || v.a[1].i() > MAX) return "Eşya adedi 1 ile 200 arasında olmalı"; for (auto& o : d.items) if (o.first == v.a[0].i()) return "Aynı eşya iki kez eklenmiş"; d.items.push_back({v.a[0].i(), v.a[1].i()}); }
    if (d.items.empty() && !d.seeds) return "En az bir eşya veya rastgele tohum ekle"; if (!whole("rareItem", 0, 2000000000, d.rareItem) || (d.rareItem && !isItem(d.rareItem))) return "Şans eşyası geçersiz"; d.rareChance = 0; if (d.rareItem) { const J& c = q["rareChance"]; if (c.t != J::Num || !(c.num() > 0 && c.num() <= 1)) return "Şans %0 ile %100 arasında olmalı"; d.rareChance = c.num(); for (auto& o : d.items) if (o.first == d.rareItem) return "Şans eşyası zaten pakette var"; }
    d.gold = q["gold"].yes(); d.star = q["star"].yes(); d.on = q["on"].yes(); return ""; }
  J adminShop() const { J l = J::arr(); for (auto& d : shop) { J o = dealJ(d); o.set("name", d.name()); o.set("about", d.about()); l.push(o); } return J::obj({{"shop",l}, {"own",ownShop}}); }
  void shopChanged(const std::string& what) { ownShop = true; note("Mağaza: "+what); showShop(); }
  void showShop() { const J c = catalogJ(shop); for (auto& [n, o] : conns) { env.send(n, c); if (isSteam(o.token)) env.send(n, packsJ()); } }   // older games drop the gem packs with the old list
  std::string adminDeal(const std::string& id, const J& q) {
    Deal d; if (const std::string why = dealOf(q, d); !why.empty()) return why; Deal* was = id.empty() ? nullptr : dealAt(id); if (!id.empty() && !was) return "Ürün bulunamadı"; if (was) { d.id = id; *was = d; shopChanged(d.name()+" düzenlendi"); return ""; }
    if (shop.size() >= 800) return "Mağazada en fazla 800 ürün olabilir"; d.id = "x"+newToken().substr(0, 12); shop.insert(shop.begin(), d); shopChanged(d.name()+" eklendi"); return ""; }
  std::string adminDealGone(const std::string& id) { const Deal* d = dealAt(id); if (!d) return "Ürün bulunamadı"; const std::string n = d->name(); shop.erase(shop.begin()+(d-shop.data())); shopChanged(n+" silindi"); return ""; }
  // one step up or down among the things on the same shelf
  std::string adminDealMove(const std::string& id, bool up) { Deal* d = dealAt(id); if (!d) return "Ürün bulunamadı"; for (int k = int(d-shop.data())+(up ? -1 : 1); k >= 0 && k < int(shop.size()); k += up ? -1 : 1) if (shop[k].cat == d->cat) { std::swap(shop[k], *d); shopChanged(shop[k].name()+(up ? " öne alındı" : " geriye alındı")); return ""; } return ""; }
  std::string adminShopReset() { shop = firstShop(); shopChanged("varsayılana döndü"); ownShop = false; return ""; }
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
    for (auto& [k, v] : s["worn"].o) { const int id = atoi(k.c_str()); if (!isGear(id) || !isItem(id)) return "Bu eşya giyilemez"; const char* w = item(id)->wear; if (v.yes()) q.worn[w] = id; else if (auto o = q.worn.find(w); o != q.worn.end() && o->second == id) q.worn.erase(o); said(std::string(item(id)->name)+(v.yes() ? " giydirildi" : " çıkarıldı")); }
    std::erase_if(q.worn, [&](auto& w) { return !q.inv.count(w.second); }); if (what.empty()) return "Değişen bir şey yok"; Profile& p = profileOf(t); const bool mod = p.mod != q.mod, name = p.nick != q.nick; p = q; note(was+": "+what);
    if (const int id = connOf(t)) { Conn& c = conns.at(id); if (name) { std::set<std::string> used; for (auto& [n, o] : conns) if (n != id) used.insert(o.name); const std::string base = !q.nick.empty() ? q.nick : c.real; std::string n = base; for (int k = 2; used.count(n); k++) n = base+std::to_string(k); c.name = n; if (c.world) c.world->rename(id, n); else env.send(id, J::obj({{"t","nick"}, {"id",0}, {"name",n}})); } if (mod) { if (!q.mod && c.hidden) { c.hidden = false; if (c.world) c.world->hide(id, false); env.send(id, J::obj({{"t","invis"}, {"on",false}})); } if (c.world) c.world->modded(id); env.send(id, J::obj({{"t","msg"}, {"s",q.mod ? "You are now a moderator" : "You are no longer a moderator"}})); } }
    show(t); return ""; }
  // for someone who forgot theirs; signs them out everywhere
  std::string adminPassword(const std::string& key, const std::string& salt, const std::string& hash) { const std::string t = tokenOf(key); for (auto& [n, a] : accounts) if (a.token == t) { a.salt = salt; a.hash = hash; a.open.clear(); note(a.name+": parolası yenilendi"); return ""; } return "Bu oyuncunun hesabı yok"; }
  std::string adminGems(const std::string& key, const J& n) { const std::string t = tokenOf(key); if (t.empty()) return "Oyuncu bulunamadı"; if (!n.isInt() || n.i() < 1 || n.i() > 100000000) return "Miktar 1 ile 100 milyon arasında olmalı"; Profile& p = profileOf(t); if (p.gems > 2000000000-n.i()) return "Oyuncunun gem sınırı aşılıyor"; p.gems += n.i(); note(nameOf(t)+": "+std::to_string(n.i())+" gem yollandı"); show(t); if (const int id = connOf(t)) env.send(id, J::obj({{"t","gift"}, {"n",n.i()}, {"gems",p.gems}})); return ""; }
  // arrives exactly like a purchase, without taking gems or money
  std::string adminPack(const std::string& key, const std::string& pack) {
    const std::string t = tokenOf(key); if (t.empty()) return "Oyuncu bulunamadı"; Profile& p = profileOf(t); const int id = connOf(t);
    for (auto& k : PACKS) if (pack == k.id) { if (p.gems > 2000000000-k.gems) return "Oyuncunun gem sınırı aşılıyor"; p.gems += k.gems; note(nameOf(t)+": "+k.name+" paketi verildi"); show(t); if (id) env.send(id, J::obj({{"t","packpaid"}, {"n",k.gems}, {"gems",p.gems}})); return ""; }
    for (auto& k : shop) if (pack == k.id) { std::map<int,int> got; if (!deliver(p, k, env, got).empty()) return k.single() && isGear(k.items[0].first) ? "Oyuncuda bu eşya zaten var" : "Oyuncunun envanterinde yer yok"; note(nameOf(t)+": "+k.name()+" paketi verildi"); show(t); if (id) env.send(id, J::obj({{"t","bought"}, {"got",bagJ(got)}})); return ""; }
    return "Paket bulunamadı"; }
 private:
  void enter(int id, std::string n, const std::string& door) { Conn& c = conns.at(id); bool ok = !n.empty() && n.size() <= 16; for (char& q : n) { if (q >= 'a' && q <= 'z') q -= 32; if (!((q >= 'A' && q <= 'Z') || (q >= '0' && q <= '9'))) ok = false; }
      if (!ok) return env.send(id, J::obj({{"t","msg"}, {"s","World names can only use letters and numbers"}}));
      if (!worlds.count(n) && worlds.size() >= 200) return env.send(id, J::obj({{"t","msg"}, {"s","The server has no room for a new world"}}));
      if (auto k = worlds.find(n); k != worlds.end()) if (auto q = k->second->kicked.find(c.token); q != k->second->kicked.end()) { if (q->second > env.now()) { out(id); env.send(id, J::obj({{"t","kicked"}})); lobby(id); return env.send(id, J::obj({{"t","msg"}, {"s","A moderator removed you from this world, try again later"}})); } k->second->kicked.erase(q); }
      out(id); auto& w = worlds[n]; if (!w) w = std::make_unique<World>(env, profiles, n); c.world = w.get(); return w->join(id, c.token, c.flag, c.name, door, c.hidden); }
  void out(int id) { auto it = conns.find(id); if (it == conns.end() || !it->second.world) return; World* w = it->second.world; it->second.world = nullptr; w->leave(id); changed |= w->dirty; if (w->players.empty() && !w->touched) worlds.erase(w->name); }
  void lobby(int id) { std::vector<World*> l; for (auto& w : worlds) if (w.second->seenCount() || w.first == "START") l.push_back(w.second.get()); std::stable_sort(l.begin(), l.end(), [](World* a, World* b) { return a->seenCount() > b->seenCount(); });
    const std::string me = conns.count(id) ? conns.at(id).token : ""; J a = J::arr(); bool start = false; for (auto* w : l) { if (a.a.size() >= 12) break; J e = J::obj({{"n",w->name}, {"c",w->seenCount()}}); if (w->ownerToken == me) e.set("m", true); if (!w->ownerToken.empty()) e.set("o", w->ownerName); a.push(e); start |= w->name == "START"; } if (!start) a.push(J::obj({{"n","START"}, {"c",0}})); if (ours("CARNIVAL") && std::none_of(a.a.begin(), a.a.end(), [](const J& e) { return e["n"].s == "CARNIVAL"; })) a.push(J::obj({{"n","CARNIVAL"}, {"c",0}})); int more = 0; for (auto& [n, w] : worlds) if (more < 8 && !me.empty() && w->ownerToken == me && std::find(l.begin(), l.end(), w.get()) == l.end()) { a.push(J::obj({{"n",n}, {"c",0}, {"o",w->ownerName}, {"m",true}})); more++; }
    env.send(id, J::obj({{"t","lobby"}, {"l",a}})); }
};
}
