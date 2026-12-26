// Rule tests:  ctest --test-dir cpp/build
#include "sim.hpp"
#include <iostream>
#define CHECK(x) do { if (!(x)) { std::cerr << "HATA satır " << __LINE__ << ": " #x "\n"; return 1; } } while (0)
using namespace sim;
int main() {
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
  at(1, "hit", 90, GY); CHECK(w.map[GY*WW+90] == last(1, "welcome")["map"].a[GY*WW+90].i()); at(1, "hit", SPAWN, GY); CHECK(last(1, "msg")["s"].s == "Ana kaya kırılamaz");
  // placing, out of reach, on a player
  inv[1] = 3; at(1, "use", 52, GY, 1); CHECK(w.map[key] == 1 && inv[1] == 2); at(1, "use", 52, GY, 1); CHECK(inv[1] == 2); at(1, "use", SPAWN, GY-2, 1); CHECK(inv[1] == 2 || w.map[(GY-2)*WW+SPAWN] == 1); at(1, "use", 52, GY-1, 999); at(1, "use", 52, GY-1, -5);
  // seeds, splicing, harvest
  inv[SEED+1] = 1; inv[SEED+2] = 2; at(1, "use", 52, GY-1, SEED+1); at(1, "use", 52, GY-1, SEED+2); CHECK(w.trees.at(key-WW).k == 5 && w.trees.at(key-WW).mixed); at(1, "use", 52, GY-1, SEED+2); CHECK(inv[SEED+2] == 1);
  at(1, "hit", 52, GY); CHECK(last(1, "msg")["s"].s.find("ağacı") != std::string::npos); now += 36000; const size_t d0 = w.drops.size(); at(1, "hit", 52, GY-1); CHECK(!w.trees.count(key-WW) && w.drops.size() == d0+1);
  say(1, J::obj({{"t","p"}, {"s",J::list({52*T+16, GY*T, 0, 0, 1, 1, "", 0, 1})}})); now += 400; w.tick(); CHECK(inv[5] == 5); CHECK(last(2, "ps")["l"].a.size() == 1);
  // shop, gear, trash
  say(1, J::obj({{"t","buy"}, {"id","pickaxe"}})); CHECK(!inv.count(PICKAXE)); a.prof->gems = 100200; say(1, J::obj({{"t","buy"}, {"id","pickaxe"}})); say(1, J::obj({{"t","buy"}, {"id","pickaxe"}})); CHECK(a.prof->gems == 200 && a.prof->worn["hand"] == PICKAXE);
  a.prof->gems = 50200; say(1, J::obj({{"t","buy"}, {"id","wings"}})); CHECK(a.prof->gems == 200 && inv[WINGS] == 1); a.prof->gems = 195;
  w.map[key] = 1; at(1, "hit", 52, GY); at(1, "hit", 52, GY); CHECK(!w.map[key]); say(1, J::obj({{"t","wear"}, {"item",PICKAXE}})); CHECK(!a.prof->worn.count("hand")); say(1, J::obj({{"t","trash"}, {"item",PICKAXE}, {"n",1}})); CHECK(!inv.count(PICKAXE)); say(1, J::obj({{"t","toss"}, {"item",5}, {"n",-3}})); CHECK(inv[5] == 5);
  // locks
  inv[LOCK] = 2; at(1, "use", 53, GY-1, LOCK); CHECK(w.ownerName == "Guest" && inv[LOCK] == 1); auto before = w.map; for (int n = 0; n < 8; n++) at(2, "hit", 51, GY); CHECK(w.map == before && last(2, "msg")["s"].s.find("kilitli") != std::string::npos);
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
  // save and load
  J sv; CHECK(J::parse(h.save().str(), sv)); Hub h2(env(), sv); CHECK(h2.worlds["KALE"]->map == w.map && h2.worlds["KALE"]->bg == w.bg && h2.worlds["KALE"]->ownerToken == a.token && h2.profiles[a.token]->gems == 195);
  enter(1, "BOS"); say(1, J::obj({{"t","exit"}})); CHECK(!h.worlds.count("BOS")); enter(1, "START"); inv[LOCK] = 1; at(1, "use", 51, GY-1, LOCK); CHECK(h.worlds["START"]->ownerToken.empty());
  // junk must never crash it
  std::mt19937 g(7); const char* ks[] = {"p","chat","buy","wear","trash","toss","hit","use","enter","flag","hi","exit"}; for (int n = 0; n < 200000; n++) { auto v = [&]() -> J { switch (g()%7) { case 0: return J(); case 1: return int(g()%400)-100; case 2: return 1e300; case 3: return "START"; case 4: return J::list({1,"x",3}); case 5: return -.5; default: return int(g()%60); } }; J s = J::arr(); for (unsigned c = g()%11; c--;) s.push(v()); now += 50; h.handle(1+g()%3, J::obj({{"t",ks[g()%12]}, {"s",g()%2 ? s : v()}, {"i",v()}, {"j",v()}, {"item",v()}, {"n",v()}, {"id",v()}, {"w",v()}, {"flag",v()}, {"token",v()}})); if (n%50 == 0) { sent.clear(); h.tick(); } }
  std::cout << "kurallar tamam\n";
}
