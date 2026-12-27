// Rule tests:  ctest --test-dir cpp/build
#include "ads.hpp"
#include "sim.hpp"
#include <iostream>
#define CHECK(x) do { if (!(x)) { std::cerr << "HATA satır " << __LINE__ << ": " #x "\n"; return 1; } } while (0)
using namespace sim;
int main() {
  sim::worldSize(true);   // the rules are checked on small flat worlds
  double now = 1e6, q = .99; std::vector<std::pair<int, J>> sent; auto env = [&] { return Env{[&](int id, const J& m) { sent.push_back({id, m}); }, [&] { return now; }, [&] { return q; }}; };
  auto last = [&](int id, const char* t) { for (size_t i = sent.size(); i--;) if (sent[i].first == id && sent[i].second["t"].s == t) return sent[i].second; return J(); };
  J j; CHECK(J::parse(R"({"a":[1,-2.5,true,null,"\u015f\ud83d\ude00\n"],"b":{}})", j)); CHECK(j["a"].a[4].s == "ş😀\n"); J k2; CHECK(J::parse(j.str(), k2) && k2.str() == j.str());
  for (const char* bad : {"", "{", "[1,]", "{\"a\"}", "tru", "\"\x01\"", "[1] x", "\"\\ud8\""}) { J b; CHECK(!J::parse(bad, b)); } CHECK(!J::parse(std::string(5000, '['), j));
  CHECK(World::clean("  a \n\t b\xE2\x80\xAE c\xff ", 90) == "a b c"); CHECK(World::clean(std::string(200, 'x'), 90).size() == 90);
  std::set<int> got{1,2,17,18}; for (int n = 0; n < 20; n++) for (auto& r : RECIPES) if (got.count(r[0]) && got.count(r[1])) got.insert(r[2]); CHECK(got.size() == 16);

  Hub h(env()); auto say = [&](int id, J m) { now += 200; h.handle(id, m); }; auto hi = [&](int id) { say(id, J::obj({{"t","hi"}, {"token",""}})); }; auto enter = [&](int id, const char* w) { say(id, J::obj({{"t","enter"}, {"w",w}})); };
  auto at = [&](int id, const char* t, int i, int jj, int it = 0) { say(id, J::obj({{"t",t}, {"i",i}, {"j",jj}, {"item",it}})); };
  hi(1); hi(2); CHECK(!last(1, "catalog")["items"].a.empty() && !last(1, "catalog")["shop"].a.empty()); enter(1, "kale"); enter(2, "../x"); CHECK(!last(2, "welcome")); enter(2, "KALE"); CHECK(last(2, "welcome")["players"].a.size() == 1); CHECK(last(2, "hello")["name"].s == "Guest2");
  World& w = *h.worlds["KALE"]; Player& a = w.players.at(1); auto& inv = a.prof->inv; const int key = GY*WW+52;
  // block, then the wall behind it
  w.map[key] = 1; for (int n = 0; n < 2; n++) at(1, "hit", 52, GY); CHECK(w.map[key] == 1 && last(2, "dmg")["n"].i() == 2); at(1, "hit", 52, GY); CHECK(!w.map[key] && w.bg[key] == CAVE); for (int n = 0; n < 3; n++) at(1, "hit", 52, GY); CHECK(!w.bg[key]);
  at(1, "hit", 90, GY); CHECK(w.map[GY*WW+90] == last(1, "welcome")["map"].a[GY*WW+90].i()); at(1, "hit", SPAWN, GY); CHECK(last(1, "msg")["s"].s == "Bedrock cannot be broken");
  // placing, out of reach, on a player
  inv[1] = 3; at(1, "use", 52, GY, 1); CHECK(w.map[key] == 1 && inv[1] == 2); at(1, "use", 52, GY, 1); CHECK(inv[1] == 2); at(1, "use", SPAWN, GY-2, 1); CHECK(inv[1] == 2 || w.map[(GY-2)*WW+SPAWN] == 1); at(1, "use", 52, GY-1, 999); at(1, "use", 52, GY-1, -5);
  // seeds, splicing, harvest
  inv[SEED+1] = 1; inv[SEED+2] = 2; at(1, "use", 52, GY-1, SEED+1); at(1, "use", 52, GY-1, SEED+2); CHECK(w.trees.at(key-WW).k == 5 && w.trees.at(key-WW).mixed); at(1, "use", 52, GY-1, SEED+2); CHECK(inv[SEED+2] == 1);
  at(1, "hit", 52, GY); CHECK(last(1, "msg")["s"].s.find("tree") != std::string::npos); now += 36000; const size_t d0 = w.drops.size(); at(1, "hit", 52, GY-1); CHECK(!w.trees.count(key-WW) && w.drops.size() == d0+1);
  say(1, J::obj({{"t","p"}, {"s",J::list({52*T+16, GY*T, 0, 0, 1, 1, "", 0, 1})}})); now += 400; w.tick(); CHECK(inv[5] == 5); CHECK(last(2, "ps")["l"].a.size() == 1);
  // shop, gear, trash
  say(1, J::obj({{"t","buy"}, {"id","pickaxe"}})); CHECK(!inv.count(PICKAXE)); a.prof->gems = 100200; say(1, J::obj({{"t","buy"}, {"id","pickaxe"}})); say(1, J::obj({{"t","buy"}, {"id","pickaxe"}})); CHECK(a.prof->gems == 200 && a.prof->worn["hand"] == PICKAXE);
  a.prof->gems = 50200; say(1, J::obj({{"t","buy"}, {"id","wings"}})); CHECK(a.prof->gems == 200 && inv[WINGS] == 1); a.prof->gems = 195;
  w.map[key] = 1; at(1, "hit", 52, GY); at(1, "hit", 52, GY); CHECK(!w.map[key]); say(1, J::obj({{"t","wear"}, {"item",PICKAXE}})); CHECK(!a.prof->worn.count("hand")); say(1, J::obj({{"t","trash"}, {"item",PICKAXE}, {"n",1}})); CHECK(!inv.count(PICKAXE)); say(1, J::obj({{"t","toss"}, {"item",5}, {"n",-3}})); CHECK(inv[5] == 5);
  // locks
  inv[LOCK] = 2; at(1, "use", 53, GY-1, LOCK); CHECK(w.ownerName == "Guest" && inv[LOCK] == 1); auto before = w.map; for (int n = 0; n < 8; n++) at(2, "hit", 51, GY); CHECK(w.map == before && last(2, "msg")["s"].s.find("locked") != std::string::npos);
  for (auto& s : sent) if (s.first == 2) CHECK(s.second.str().find(a.token) == std::string::npos);
  // atm pack: 1000 gems -> 5 ATMs, each gives 560 gems every 24h
  const int akey = (GY-1)*WW+51;
  a.prof->gems = 1000; say(1, J::obj({{"t","buy"}, {"id","atm"}})); CHECK(a.prof->gems == 0 && inv[ATM] == 5);
  at(1, "use", 51, GY-1, ATM); CHECK(w.map[akey] == ATM && inv[ATM] == 4 && w.atms.count(akey));
  size_t ad0 = w.drops.size(); at(1, "hit", 51, GY-1); CHECK(w.drops.size() == ad0 && w.map[akey] == ATM);
  now += ATM_CD + 1000; at(1, "hit", 51, GY-1); CHECK(w.drops.size() == ad0+1 && w.drops.rbegin()->second.item == GEM && w.drops.rbegin()->second.n == 560 && w.atms[akey] > now);
  J svAtm; CHECK(J::parse(h.save().str(), svAtm)); Hub hAtm(env(), svAtm); CHECK(hAtm.worlds["KALE"]->map[akey] == ATM && hAtm.worlds["KALE"]->atms.count(akey));
  for (int n = 0; n < 6; n++) at(1, "hit", 51, GY-1); CHECK(w.map[akey] == 0 && !w.atms.count(akey));
  // xmas pack: 100 gems -> 50 Yılbaşı Elması + rare Yılbaşı Kazması (3% chance, 3x break speed)
  a.prof->gems = 100; q = 0.01; say(1, J::obj({{"t","buy"}, {"id","xmas"}})); q = 0.99;
  CHECK(a.prof->gems == 0 && inv[XMAS_BLOCK] == 50 && inv[XMAS_PICKAXE] == 1 && a.prof->worn["hand"] == XMAS_PICKAXE);
  at(1, "use", 51, GY-1, XMAS_BLOCK); CHECK(w.map[akey] == XMAS_BLOCK && inv[XMAS_BLOCK] == 49);
  size_t xd0 = w.drops.size(); q = 0.99; at(1, "hit", 51, GY-1); at(1, "hit", 51, GY-1); CHECK(w.map[akey] == 0 && w.drops.size() == xd0 && !last(1, "xmas")["win"].yes());
  at(1, "use", 51, GY-1, XMAS_BLOCK); CHECK(w.map[akey] == XMAS_BLOCK && inv[XMAS_BLOCK] == 48);
  q = 0.01; at(1, "hit", 51, GY-1); at(1, "hit", 51, GY-1); q = 0.99;
  CHECK(w.map[akey] == 0 && w.drops.size() == xd0+1 && w.drops.rbegin()->second.item == GEM && w.drops.rbegin()->second.n == 50000 && last(1, "xmas")["win"].yes());
  say(1, J::obj({{"t","wear"}, {"item",XMAS_PICKAXE}})); say(1, J::obj({{"t","trash"}, {"item",XMAS_PICKAXE}, {"n",1}})); inv.erase(XMAS_BLOCK);
  // sugarcane & chandelier farmable packs
  a.prof->gems = 70; say(1, J::obj({{"t","buy"}, {"id","sugarcane_pack"}})); say(1, J::obj({{"t","buy"}, {"id","chandelier_pack"}}));
  CHECK(a.prof->gems == 0 && inv[SUGARCANE] == 150 && inv[CHANDELIER] == 100);
  at(1, "use", 51, GY-1, CHANDELIER); CHECK(w.map[akey] == CHANDELIER && inv[CHANDELIER] == 99);
  q = 0.5; size_t cd0 = w.drops.size(); for (int n = 0; n < 5; n++) at(1, "hit", 51, GY-1);
  CHECK(w.map[akey] == 0 && w.drops.size() > cd0);
  bool bigGem = false; for (auto& [id, d] : w.drops) if (d.item == GEM && d.n >= 110) bigGem = true;
  CHECK(bigGem); q = 0.99; inv.erase(SUGARCANE); inv.erase(CHANDELIER);
  a.prof->gems = 195;
  // blocks hold in mid-air
  inv[1] = 5; w.map[(GY-4)*WW+52] = 0; at(1, "use", 52, GY-4, 1); CHECK(w.map[(GY-4)*WW+52] == 1 && inv[1] == 4);
  // lock access: only the owner gives it, it lets you build but not take the lock
  Player& b = w.players.at(2); auto& bin = b.prof->inv; bin[1] = 5; auto acc = [&](int id, const char* k, int v) { say(id, J::obj({{"t","access"}, {k,v}})); };
  acc(2, "id", 2); acc(2, "id", 1); CHECK(w.access.empty()); acc(1, "id", 1); acc(1, "id", 77); CHECK(w.access.empty()); acc(1, "id", 2); acc(1, "id", 2); CHECK(w.access.size() == 1 && last(2, "owner")["can"].yes() && !last(2, "owner")["mine"].yes() && !last(2, "owner")["list"]);
  CHECK(last(1, "owner")["list"].a.size() == 1 && last(1, "owner")["list"].a[0]["id"].i() == 2); at(2, "use", 50, GY-3, 1); CHECK(w.map[(GY-3)*WW+50] == 1 && bin[1] == 4);
  for (int n = 0; n < 12; n++) at(2, "hit", 53, GY-1); CHECK(w.map[(GY-1)*WW+53] == LOCK && last(2, "msg")["s"].s.find("owner") != std::string::npos);
  { J sv; CHECK(J::parse(h.save().str(), sv)); Hub h3(env(), sv); auto& w3 = *h3.worlds["KALE"]; CHECK(w3.access.size() == 1 && w3.access[0].token == b.token); }
  for (auto& s : sent) CHECK(s.second["t"].s == "hello" || s.second["t"].s == "welcome" || (s.second.str().find(a.token) == std::string::npos && s.second.str().find(b.token) == std::string::npos));
  acc(1, "n", w.access[0].n); CHECK(w.access.empty() && !last(2, "owner")["can"].yes()); at(2, "use", 50, GY-4, 1); CHECK(!w.map[(GY-4)*WW+50]);
  // trade: ask, answer, offer, agree twice
  auto tr = [&](int id, const char* act, J x = J::obj()) { x.set("t", "trade"); x.set("a", act); say(id, x); }; auto agree = [&](int id) { tr(id, "ok", J::obj({{"v",last(id, "trade")["v"].i()}})); }; auto open = [&] { now += 25000; tr(1, "ask", J::obj({{"id",2}})); CHECK(last(2, "trade")["s"].s == "ask"); tr(2, "ask", J::obj({{"id",1}})); CHECK(w.trades.size() == 1); return 0; };
  inv.clear(); bin.clear(); inv[5] = 10; bin[7] = 4; bin[SEED+1] = 2; a.prof->gems = 195; b.prof->gems = 40;
  tr(1, "ask", J::obj({{"id",1}})); tr(1, "ok"); CHECK(w.trades.empty()); now += 25000; tr(1, "ask", J::obj({{"id",2}})); tr(2, "no", J::obj({{"id",1}})); tr(2, "ask", J::obj({{"id",1}})); CHECK(w.trades.empty()); tr(1, "no", J::obj({{"id",2}}));
  CHECK(!open()); tr(1, "offer", J::obj({{"item",5}, {"n",11}})); tr(1, "offer", J::obj({{"item",5}, {"n",-1}})); CHECK(w.trades[0].items[0].empty()); tr(1, "offer", J::obj({{"item",5}, {"n",6}})); tr(2, "offer", J::obj({{"item",7}, {"n",4}}));
  agree(1); const int oldV = w.trades[0].v; tr(2, "offer", J::obj({{"item",7}, {"n",3}})); CHECK(!w.trades[0].ok[0]); tr(1, "ok", J::obj({{"v",oldV}})); CHECK(!w.trades[0].ok[0]);
  agree(1); agree(2); CHECK(w.trades[0].stage == 2 && inv[5] == 10); agree(1); agree(1); CHECK(inv[5] == 10); agree(2); CHECK(w.trades.empty() && inv[5] == 4 && inv[7] == 3 && bin[5] == 6 && bin[7] == 1 && a.prof->gems == 195 && b.prof->gems == 40);
  // things that went missing, a full bag, leaving
  CHECK(!open()); tr(1, "offer", J::obj({{"item",5}, {"n",4}})); agree(1); agree(2); agree(1); say(1, J::obj({{"t","trash"}, {"item",5}, {"n",1}})); agree(2); CHECK(w.trades.empty() && inv[5] == 3 && bin[5] == 6);
  bin[5] = MAX-1; CHECK(!open()); tr(1, "offer", J::obj({{"item",5}, {"n",3}})); agree(1); agree(2); agree(1); agree(2); CHECK(w.trades.empty() && inv[5] == 3 && bin[5] == MAX-1);
  CHECK(!open()); agree(1); agree(2); CHECK(w.trades[0].stage == 1); tr(1, "cancel"); CHECK(w.trades.empty() && last(2, "trade")["s"].i(-1) == 0); CHECK(!open()); say(2, J::obj({{"t","exit"}})); CHECK(w.trades.empty()); enter(2, "KALE"); a.prof->gems = 195;
  // placed doors: inside the world, to another world, closed ones; settings only for people on the lock
  auto here = [&](int id, int i, int jj) { say(id, J::obj({{"t","p"}, {"s",J::list({i*T+16, jj*T+T, 0, 0, 1, 1, "", 0, 1})}})); }; const int g1 = (GY-3)*WW+48, g2 = (GY-6)*WW+48; here(1, 50, GY-4); inv[ENTRANCE] = 2; inv[MUSICBOX] = inv[ROULETTE] = 1; inv[PLATFORM] = 3; inv[VELVET] = 2;
  at(1, "use", 48, GY-3, ENTRANCE); at(1, "use", 48, GY-6, ENTRANCE); CHECK(w.map[g1] == ENTRANCE && w.map[g2] == ENTRANCE && !solid(ENTRANCE));
  auto gate = [&](int id, int jj, const char* nm, const char* to, bool op) { say(id, J::obj({{"t","gate"}, {"i",48}, {"j",jj}, {"label","Üst \n kat"}, {"id",nm}, {"to",to}, {"open",op}})); }; auto pass = [&](int id, int jj) { now += 1000; say(id, J::obj({{"t","go"}, {"i",48}, {"j",jj}})); };
  gate(2, GY-3, "x", "y", true); CHECK(w.gates[g1].id.empty()); gate(1, GY-3, "alt", "ust", true); gate(1, GY-6, "ust!", "BOS2:kapı", false); CHECK(w.gates[g1].label == "Üst kat" && w.gates[g1].to == "UST" && w.gates[g2].id == "UST" && w.gates[g2].to == "BOS2:KAP");
  here(1, 48, GY-3); pass(1, GY-3); CHECK(int(last(1, "tp")["y"].num()) == (GY-5)*T); here(2, 48, GY-3); pass(2, GY-3); CHECK(!last(2, "tp")); CHECK(!last(2, "gate")["to"] && last(2, "gate")["on"].yes());
  pass(2, GY-6); CHECK(!h.worlds.count("BOS2")); gate(1, GY-6, "ust", "BOS2:KAP", true); hi(3); enter(3, "KALE"); here(3, 48, GY-6); pass(3, GY-6); CHECK(last(3, "welcome")["world"].s == "BOS2" && !last(3, "welcome")["at"]); say(3, J::obj({{"t","exit"}}));
  // music box, wheel, platform, wall paper
  here(1, 50, GY-4); at(1, "use", 49, GY-5, MUSICBOX); at(1, "use", 50, GY-6, ROULETTE); say(1, J::obj({{"t","tune"}, {"i",49}, {"j",GY-5}, {"n",3}})); say(2, J::obj({{"t","tune"}, {"i",49}, {"j",GY-5}, {"n",1}})); say(1, J::obj({{"t","tune"}, {"i",49}, {"j",GY-5}, {"n",99}})); CHECK(w.tunes[(GY-5)*WW+49].n == 3 && last(2, "tune")["n"].i() == 3);
  here(2, 50, GY-4); at(2, "hit", 50, GY-6); CHECK(last(1, "spin") && !last(1, "spun")); q = .5; now += SPIN_MS; h.tick(); q = .99; CHECK(last(1, "spun")["n"].i() == 18 && last(1, "spun")["s"].s.find("red") != std::string::npos && w.map[(GY-6)*WW+50] == ROULETTE);
  at(1, "use", 51, GY-3, PLATFORM); CHECK(w.map[(GY-3)*WW+51] == PLATFORM); here(1, 50, GY-4); say(1, J::obj({{"t","toss"}, {"item",PLATFORM}, {"n",1}})); CHECK(int(w.drops.rbegin()->second.y) == (GY-3)*T-7); at(1, "use", 52, GY-5, VELVET); CHECK(w.bg[(GY-5)*WW+52] == VELVET); for (int n = 0; n < 3; n++) at(1, "hit", 52, GY-5); CHECK(!w.bg[(GY-5)*WW+52] && w.drops.rbegin()->second.item == VELVET);
  { J sv; CHECK(J::parse(h.save().str(), sv)); Hub h4(env(), sv); auto& w4 = *h4.worlds["KALE"]; CHECK(w4.gates[g1].to == "UST" && w4.gates[g2].open && w4.tunes.size() == 1 && w4.map == w.map); }
  for (int n = 0; n < 4; n++) at(1, "hit", 49, GY-5); CHECK(w.tunes.empty());
  // save and load
  J sv; CHECK(J::parse(h.save().str(), sv)); Hub h2(env(), sv); CHECK(h2.worlds["KALE"]->map == w.map && h2.worlds["KALE"]->bg == w.bg && h2.worlds["KALE"]->ownerToken == a.token && h2.profiles[a.token]->gems == 195);
  enter(1, "BOS"); say(1, J::obj({{"t","exit"}})); CHECK(!h.worlds.count("BOS")); enter(1, "START"); inv[LOCK] = 1; at(1, "use", 51, GY-1, LOCK); CHECK(h.worlds["START"]->ownerToken.empty());
  { Hub h5(env()); J hello; auto in = [&](int id, const std::string& tk, bool back) { h5.handle(id, J::obj({{"t","hi"}, {"token",tk}, {"back",back}})); return last(id, "hello")["token"].s; }; const std::string tk = in(11, "", false); CHECK(in(12, tk, false) != tk && in(13, tk, true) == tk && h5.conns.size() == 2 && !h5.conns.count(11)); }
  { // the example from the ad network's own documentation, then one reward and nothing for repeats or strangers
    auto q = ads::query("transaction_id=8ee08f32ae611231b0a49d1bd66e9bf193132561&amount=0.10&payout=1.50&user_id=testuser123456&click_id=1234abcd5678021&offer_name=TEST+OFFER"); const std::string k = "9f2228fea0d8e7ce10b2ac36053db14c", s = "62a32725866780ada1dec3d62232645f2801e05a91df7b0202e9b780f804f04b"; CHECK(ads::genuine(q, k, s) && !ads::genuine(q, "", s) && !ads::genuine(q, k, "")); q["amount"] = "9"; CHECK(!ads::genuine(q, k, s));
    CHECK(sha::hex(sha::raw("abc")) == "ba7816bf8f01cfea414140de5dae2223b00361a396177a9cb410ff61f20015ad");
    Hub h6(env()); h6.adGems = 100; h6.handle(21, J::obj({{"t","hi"}})); const std::string tk = last(21, "hello")["token"].s, id = last(21, "ad")["id"].s; h6.handle(21, J::obj({{"t","enter"}, {"w","START"}})); const int was = h6.profiles[tk]->gems; CHECK(ads::goodId(id) && h6.reward(id, "a1") && !h6.reward(id, "a1") && !h6.reward(std::string(32, 'a'), "a2") && h6.profiles[tk]->gems == was+100 && last(21, "adpaid")["gems"].i() == was+100);
    J sv; CHECK(J::parse(h6.save().str(), sv)); Hub h7(env(), sv); h7.adGems = 100; CHECK(!h7.reward(id, "a1") && h7.reward(id, "a3") && h7.profiles[tk]->gems == was+200); }
  { // locks, golden love, the furnace, levels
    double t2 = 1e6, luck = .99; std::vector<J> got; Hub f(Env{[&](int, const J& m) { got.push_back(m); }, [&] { return t2; }, [&] { return luck; }}); auto say = [&](J m) { t2 += 200; f.handle(1, m); }; auto seen = [&](const char* t) { for (size_t i = got.size(); i--;) if (got[i]["t"].s == t) return got[i]; return J(); }; auto spot = [](const char* t, int i, int j, int it = 0) { return J::obj({{"t",t}, {"i",i}, {"j",j}, {"item",it}}); };
    say(J::obj({{"t","hi"}, {"token",""}})); say(J::obj({{"t","enter"}, {"w","OCAK"}})); World& w = *f.worlds["OCAK"]; Player& p = w.players.at(1); auto& inv = p.prof->inv; for (auto& o : SHOP) CHECK(o.item != PLATINUM && o.item != CRYSTAL);
    inv[LOCK] = 99; say(J::obj({{"t","fuse"}, {"item",LOCK}})); CHECK(inv[LOCK] == 99 && !inv.count(PLATINUM)); inv[LOCK] = 120; say(J::obj({{"t","fuse"}, {"item",LOCK}})); CHECK(inv[LOCK] == 20 && inv[PLATINUM] == 1); say(J::obj({{"t","fuse"}, {"item",PLATINUM}})); CHECK(inv[LOCK] == 120 && !inv.count(PLATINUM)); inv[PLATINUM] = 1; say(J::obj({{"t","fuse"}, {"item",PLATINUM}})); CHECK(inv[PLATINUM] == 1); 
    say(spot("use", 51, GY-3, PLATINUM)); CHECK(w.ownerToken == p.token && w.map[(GY-3)*WW+51] == PLATINUM);
    const int key = (GY-1)*WW+52; inv[LOVE] = 200; auto smash = [&](double l) -> size_t { luck = .99; say(spot("use", 52, GY-1, LOVE)); CHECK(w.map[key] == LOVE); luck = l; const size_t n = w.drops.size(); for (int k = 0; k < 4; k++) say(spot("hit", 52, GY-1)); luck = .99; CHECK(!w.map[key]); return w.drops.size()-n; }; CHECK(smash(.151) == 0 && smash(.149) == 1 && w.drops.rbegin()->second.item == CRYSTAL); w.drops.clear();
    // what lies in a furnace stays there until it is shut or emptied
    inv[FURNACE] = 1; inv[LOVE] = 200; inv[CRYSTAL] = 2; inv[WINGS] = 1; say(spot("use", 51, GY-1, FURNACE)); CHECK(w.map[(GY-1)*WW+51] == FURNACE); say(J::obj({{"t","p"}, {"s",J::list({50*T+20, GY*T, 0, 0, 1, 1, "", 0, 1})}})); auto toss = [&](int k, int n) { say(J::obj({{"t","toss"}, {"item",k}, {"n",n}})); };
    toss(LOVE, 150); toss(CRYSTAL, 2); toss(WINGS, 1); t2 += 1000; w.tick(); CHECK(w.drops.size() == 3 && inv[LOVE] == 50 && !inv.count(WINGS)); say(spot("look", 51, GY-1)); CHECK(seen("fit")["have"].a[2].i() == 150); say(spot("cook", 51, GY-1)); CHECK(w.drops.size() == 3 && seen("msg")["s"].s == "The furnace needs 50 more Golden Love Block"); toss(LOVE, 50); say(spot("cook", 51, GY-1)); CHECK(seen("chat")["s"].s == "SCIENCE!" && seen("cook") && w.drops.size() == 2); t2 += 1000; w.tick(); CHECK(inv[GOLD_WINGS] == 1 && w.drops.size() == 1 && w.drops.begin()->second.n == 1); say(spot("empty", 51, GY-1)); CHECK(inv[CRYSTAL] == 1 && w.drops.empty()); say(spot("cook", 51, GY-1)); CHECK(inv[GOLD_WINGS] == 1);
    // levels survive a save
    const int g = p.prof->gems; p.prof->lv = 1; p.prof->xp = xpNeed(1)-1; inv[LOVE] = 1; smash(.99); CHECK(p.prof->lv == 2 && p.prof->xp == 1 && p.prof->gems == g+100 && seen("lvl")["lv"].i() == 2); J sv; CHECK(J::parse(f.save().str(), sv)); Hub f2(Env{[](int, const J&) {}, [&] { return t2; }, [&] { return luck; }}, sv); auto& q = *f2.profiles[p.token]; CHECK(q.lv == 2 && q.xp == 1 && f2.worlds["OCAK"]->map == w.map);
    // Steam: a guest's things move into the account once, an account cannot be entered by naming it
    const std::string guest = p.token; f.leave(1); f.hello(2, J::obj({{"token",guest}}), "76561198000000001", "Ali \xC5\x9E"); CHECK(!f.profiles.count(guest) && f.profiles["steam-76561198000000001"]->lv == 2 && w.ownerToken == "steam-76561198000000001" && f.conns[2].name == "Ali \xC5\x9E" && seen("hello")["token"].s.empty());
    f.handle(3, J::obj({{"t","hi"}, {"token","steam-76561198000000001"}, {"back",true}})); CHECK(f.conns.count(2) && f.conns[3].token != "steam-76561198000000001" && f.conns[3].name == "Guest"); f.hello(4, J(), "76561198000000001", "Yeni"); CHECK(!f.conns.count(2) && f.conns[4].name == "Yeni");
    // a paid order counts once, also after a restart
    CHECK(f.order(3, PACKS[0]).empty()); const std::string o = f.order(4, PACKS[1]); auto& acc = *f.profiles["steam-76561198000000001"]; const int g0 = acc.gems; CHECK(!o.empty() && acc.gems == g0); J s3; CHECK(J::parse(f.save().str(), s3)); CHECK(f.payOrder(o) && !f.payOrder(o) && acc.gems == g0+PACKS[1].gems && !f.payOrder("1")); f.dropOrder(o); CHECK(f.orders.count(o)); Hub f3(Env{[](int, const J&) {}, [&] { return t2; }, [&] { return luck; }}, s3); CHECK(f3.payOrder(o)); J s4; CHECK(J::parse(f3.save().str(), s4)); Hub f4(Env{[](int, const J&) {}, [&] { return t2; }, [&] { return luck; }}, s4); CHECK(!f4.payOrder(o)); }
  { // the admin panel and moderators
    double t2 = 1e6; std::vector<std::pair<int, J>> got; auto mk = [&] { return Env{[&](int id, const J& m) { got.push_back({id, m}); }, [&] { return t2; }, [] { return .99; }}; }; Hub f(mk()); auto seen = [&](int id, const char* t) { for (size_t i = got.size(); i--;) if (got[i].first == id && got[i].second["t"].s == t) return got[i].second; return J(); }; auto say = [&](int id, J m) { t2 += 1000; f.handle(id, m); };
    for (int id : {1, 2, 3}) { say(id, J::obj({{"t","hi"}, {"token",""}})); if (id < 3) say(id, J::obj({{"t","enter"}, {"w","PANEL"}})); } auto L = f.adminList("", ""); CHECK(L["total"].i() == 3 && L["online"].i() == 3); auto key = [&](const char* n) { return f.adminList(n, "")["list"].a.at(0)["key"].s; }; const std::string k1 = f.adminList("panel", "")["list"].a[0]["name"].s == "Guest" ? f.adminList("panel", "")["list"].a[0]["key"].s : f.adminList("panel", "")["list"].a[1]["key"].s, k3 = key("guest3"); CHECK(f.adminList("", "").str().find(f.conns[1].token) == std::string::npos);
    CHECK(f.adminGems(k1, 500).empty() && f.adminPlayer(k1)["gems"].i() == 500 && seen(1, "gift")["n"].i() == 500); for (J n : {J(0), J(-5), J(1.5), J("9"), J(2e9)}) CHECK(!f.adminGems(k1, n).empty()); CHECK(!f.adminGems("yok", 5).empty() && f.adminPlayer(k1)["gems"].i() == 500);
    CHECK(f.adminPack(k1, "g2").empty() && f.adminPlayer(k1)["gems"].i() == 55500 && seen(1, "packpaid")["n"].i() == 55000); CHECK(f.adminPack(k1, "wings").empty() && f.adminPlayer(k1)["inv"]["203"].i() == 1 && seen(1, "bought") && !f.adminPack(k1, "wings").empty() && f.adminPlayer(k1)["gems"].i() == 55500 && !f.adminPack(k1, "yok").empty()); CHECK(f.adminPack(k3, "lock").empty() && seen(3, "inv")["inv"]["20"].i() == 1);
    J e = J::obj({{"lv",7}, {"xp",12}, {"gems",9}, {"nick","Kaptan"}, {"mod",true}, {"inv",J::obj({{"1",20}, {"201",1}})}, {"worn",J::obj({{"201",true}, {"203",false}})}}); CHECK(f.adminEdit(k1, e).empty()); J p = f.adminPlayer(k1); CHECK(p["lv"].i() == 7 && p["xp"].i() == 12 && p["gems"].i() == 9 && p["name"].s == "Kaptan" && p["mod"].yes() && p["inv"]["1"].i() == 20 && p["worn"]["hand"].i() == 201 && !p["worn"]["back"]); CHECK(seen(2, "nick")["name"].s == "Kaptan" && seen(2, "mod")["on"].yes());
    const std::string same = f.adminPlayer(k1).str(); for (J b : {J::obj({{"lv",0}}), J::obj({{"gems",-1}}), J::obj({{"xp",99999999}}), J::obj({{"gems",5}, {"inv",J::obj({{"1",999}})}}), J::obj({{"inv",J::obj({{"4",1}})}}), J::obj({{"worn",J::obj({{"1",true}})}}), J::obj({{"mod","x"}}), J::obj({{"nick",3}}), J::obj(), J("x")}) CHECK(!f.adminEdit(k1, b).empty()); CHECK(f.adminPlayer(k1).str() == same && !f.adminEdit(k3, J::obj({{"nick","kaptan"}})).empty());
    // moderators act on people in their world, not on each other
    auto mod = [&](int id, const char* a, const char* n) { say(id, J::obj({{"t","mod"}, {"a",a}, {"name",n}, {"min",5}})); }; mod(2, "kick", "Kaptan"); CHECK(f.conns[1].world); mod(1, "mute", "guest2"); got.clear(); say(2, J::obj({{"t","chat"}, {"s","selam"}})); CHECK(!seen(1, "chat") && seen(2, "msg")); mod(1, "unmute", "Guest2"); say(2, J::obj({{"t","chat"}, {"s","selam"}})); CHECK(seen(1, "chat")["s"].s == "selam");
    mod(1, "kick", "Guest2"); CHECK(!f.conns[2].world && seen(2, "kicked") && seen(2, "lobby")); say(2, J::obj({{"t","enter"}, {"w","PANEL"}})); CHECK(!f.conns[2].world); t2 += 7e5; say(2, J::obj({{"t","enter"}, {"w","PANEL"}})); CHECK(f.conns[2].world);
    J sv; CHECK(J::parse(f.save().str(), sv)); Hub g(mk(), sv); CHECK(g.adminPlayer(k1)["mod"].yes() && g.adminPlayer(k1)["name"].s == "Kaptan" && !g.adminPlayer(k1)["on"].yes() && g.log.size() == f.log.size() && g.adminList("", "mod")["found"].i() == 1); g.handle(9, J::obj({{"t","hi"}, {"token",f.conns[1].token}})); CHECK(g.conns[9].name == "Kaptan"); }
  { // moderators: unseen, and breaking in anyone's world
    double t3 = 1e6; std::vector<std::pair<int, J>> got; Hub f(Env{[&](int id, const J& m) { got.push_back({id, m}); }, [&] { return t3; }, [] { return .99; }}); auto seen = [&](int id, const char* t) { for (size_t i = got.size(); i--;) if (got[i].first == id && got[i].second["t"].s == t) return got[i].second; return J(); }; auto say = [&](int id, J m) { t3 += 1000; f.handle(id, m); };
    for (int id : {1, 2}) { say(id, J::obj({{"t","hi"}, {"token",""}})); say(id, J::obj({{"t","enter"}, {"w","GIZLI"}})); } World& w = *f.worlds["GIZLI"]; const int i = SPAWN+2, key = GY*WW+i; w.ownerToken = f.conns[2].token; w.ownerName = "Guest2"; w.map[key] = 1; w.map[GY*WW+SPAWN] = BEDROCK; w.map[key+1] = BEDROCK;
    auto hit = [&](int x) { for (int n = 0; n < 12; n++) say(1, J::obj({{"t","hit"}, {"i",x}, {"j",GY}})); }; auto invis = [&](int id, bool on) { say(id, J::obj({{"t","mod"}, {"a","invis"}, {"on",on}})); };
    hit(i); hit(i+1); CHECK(w.map[key] == 1 && w.map[key+1] == BEDROCK); invis(1, true); CHECK(!w.players[1].hidden);
    f.profiles[f.conns[1].token]->mod = true; hit(i); hit(i+1); hit(SPAWN); CHECK(!w.map[key] && !w.map[key+1] && w.map[GY*WW+SPAWN] == BEDROCK); { const auto before = w.map; say(1, J::obj({{"t","place"}, {"i",i}, {"j",GY}, {"item",1}})); CHECK(w.map == before); }
    got.clear(); invis(1, true); CHECK(w.players[1].hidden && seen(2, "leave")["id"].i() == 1 && seen(1, "invis")["on"].yes() && w.seenCount() == 1); say(1, J::obj({{"t","enter"}, {"w","BASKA"}})); got.clear(); say(1, J::obj({{"t","enter"}, {"w","GIZLI"}})); CHECK(!seen(2, "join") && f.worlds["GIZLI"]->players[1].hidden);
    say(3, J::obj({{"t","hi"}, {"token",""}})); say(3, J::obj({{"t","enter"}, {"w","GIZLI"}})); CHECK(seen(3, "welcome")["players"].a.size() == 1 && seen(3, "welcome")["players"].a[0]["id"].i() == 2); std::string k; { const J l = f.adminList("", "mod"); k = l["list"].a.at(0)["key"].s; } got.clear(); CHECK(f.adminEdit(k, J::obj({{"mod",false}})).empty() && !f.conns[1].hidden && seen(2, "join") && !seen(1, "invis")["on"].yes());
    t3 += 36e5; say(1, J::obj({{"t","me"}})); CHECK(seen(1, "me")["played"].num() >= 36e5 && seen(1, "me")["age"].num() >= 36e5); const std::string tk = f.conns[1].token; const double pl = f.playedOf(tk); f.leave(1); CHECK(f.playedOf(tk) == pl); J sv; CHECK(J::parse(f.save().str(), sv)); CHECK(Hub(Env{[](int, const J&) {}, [&] { return t3; }, [] { return .5; }}, sv).playedOf(tk) >= pl-1); }
  { // an old world grows: everything keeps its place around the entrance, new land lies on both sides
    J sv; CHECK(J::parse(h.save().str(), sv) && oldWorlds(sv)); const Map was = w.map; const auto trees = w.trees; const auto gates = w.gates; const auto drops = w.drops; worldSize(false); std::mt19937 r(3); auto real = [&] { Env e = env(); e.rand = [&] { return std::uniform_real_distribution<double>(0, 1)(r); }; return e; };
    Hub g(real(), sv); World& n = *g.worlds["KALE"]; CHECK(int(n.map.size()) == WW*WH && n.ownerToken == w.ownerToken && n.access.size() == w.access.size()); const int ox = SPAWN-OLD_SPAWN, oy = GY-OLD_GY; bool same = true; for (int y = 0; y < OLD_H-2; y++) for (int x = 0; x < OLD_W; x++) same &= n.map[(y+oy)*WW+x+ox] == was[y*OLD_W+x]; CHECK(same && n.map[(GY-1)*WW+SPAWN] == DOOR);
    auto moved = [&](int k) { return (k/OLD_W+oy)*WW+k%OLD_W+ox; }; CHECK(n.trees.size() == trees.size() && n.gates.size() == gates.size() && n.drops.size() == drops.size()); for (auto& [k, t] : trees) CHECK(n.trees.count(moved(k)) && n.trees[moved(k)].k == t.k); for (auto& [k, t] : gates) CHECK(n.gates[moved(k)].id == t.id); for (auto& [k, d] : drops) CHECK(n.drops[k].x == d.x+ox*T && n.drops[k].y == d.y+oy*T);
    J s2; CHECK(J::parse(g.save().str(), s2) && !oldWorlds(s2)); Hub g2(real(), s2); CHECK(g2.worlds["KALE"]->map == n.map && g2.worlds["KALE"]->bg == n.bg);
    // fresh land: level at the entrance, hills elsewhere, no step higher than a jump, bedrock below
    int lo = 99, hi = 0, holes = 0; for (int k = 0; k < 40; k++) { Profiles pr; Env e = real(); World f(e, pr, "YENI"); int last = GY, a = 99, b = 0; for (int x = 0; x < WW; x++) { int y = 0; while (!f.map[y*WW+x] || f.map[y*WW+x] == DOOR) y++; if (x) CHECK(std::abs(y-last) <= 2); last = y; if (std::abs(x-SPAWN) <= 11) CHECK(y == GY); a = std::min(a, y); b = std::max(b, y); CHECK(f.map[(WH-1)*WW+x] == BEDROCK); for (int j = y; j < WH; j++) holes += !f.map[j*WW+x]; } CHECK(b-a >= 8 && a > 6); lo = std::min(lo, a); hi = std::max(hi, b); } std::cout << "zemin " << lo << ".." << hi << ", boşluk %" << holes*100/(40*WW*34) << "\n"; worldSize(true); }
  // junk must never crash it
  std::mt19937 g(7); const char* as[] = {"ask","ask","offer","offer","ok","back","cancel"}; const char* ks[] = {"p","chat","buy","wear","trash","toss","hit","use","enter","flag","hi","exit","trade","trade","access","look","gate","tune","go","fuse","cook","empty","mod"}; for (int n = 0; n < 200000; n++) { auto v = [&]() -> J { switch (g()%7) { case 0: return J(); case 1: return int(g()%400)-100; case 2: return 1e300; case 3: return "START"; case 4: return J::list({1,"x",3}); case 5: return -.5; default: return int(g()%60); } }; J s = J::arr(); for (unsigned c = g()%11; c--;) s.push(v()); now += 50; h.handle(1+g()%3, J::obj({{"t",ks[g()%19]}, {"s",g()%2 ? s : v()}, {"i",v()}, {"j",v()}, {"item",v()}, {"n",v()}, {"id",v()}, {"w",v()}, {"flag",v()}, {"token",v()}, {"a",as[g()%7]}, {"v",v()}, {"to",v()}, {"label",v()}, {"open",v()}})); if (n%50 == 0) { sent.clear(); h.tick(); } }
  std::cout << "kurallar tamam\n";
}
