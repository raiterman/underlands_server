// Online server. Speaks the same protocol as server.js, so the C++ game and browsers can meet in one world.
// PORT (8123), HOST (127.0.0.1; 0.0.0.0 lets other devices in), DATA (data/world.json), WEB (folder holding index.html)
#include "ads.hpp"
#include "net.hpp"
#include "sim.hpp"
#include <csignal>
#include <filesystem>
#include <iostream>
#include <memory>

static volatile std::sig_atomic_t quit = 0;
static std::string env(const char* k, const char* d) { const char* v = getenv(k); return v && *v ? v : d; }
static std::string lower(std::string s) { for (char& c : s) c = tolower((unsigned char)c); return s; }
static std::string header(const std::string& h, const std::string& k) { size_t p = lower(h).find("\r\n"+k+":"); if (p == std::string::npos) return ""; p += k.size()+3; size_t e = h.find("\r\n", p); while (p < e && h[p] == ' ') p++; return h.substr(p, e-p); }

struct Peer { int fd; std::string in = "", out = ""; std::shared_ptr<const std::string> file = nullptr; size_t sent = 0; bool ws = false, alive = true, dead = false, bye = false; double budget = 80, last = 0, beat = 0; };

int main() {
  const std::string port = env("PORT", "8123"), host = env("HOST", "127.0.0.1"), file = env("DATA", "data/world.json");
  const char* webEnv = getenv("WEB");
  const std::string web = webEnv ? webEnv : "";
  // new versions of the game: UPDATE/<platform>/manifest.json and the files it lists, held in memory
  const std::string updates = env("UPDATE", "update"); std::map<std::string, std::shared_ptr<const std::string>> served; std::map<std::string, int> newest; { std::error_code ec; for (auto it = std::filesystem::directory_iterator(updates, ec); !ec && it != std::filesystem::directory_iterator(); it.increment(ec)) { const std::string plat = it->path().filename().string(), dir = it->path().string()+"/"; std::string t; J m; if (!it->is_directory() || !readFile(dir+"manifest.json", t) || !J::parse(t, m) || m["v"].i() < 1) continue; const std::string at = "/update/"+plat+"/"; bool whole = true; std::map<std::string, std::shared_ptr<const std::string>> set{{at+"manifest.json", std::make_shared<const std::string>(t)}};
      for (auto& f : m["files"].a) { std::string d; const std::string& p = f["p"].s; if (p.find("..") != std::string::npos || !readFile(dir+p, d) || double(d.size()) != f["n"].num()) { whole = false; break; } set[at+std::to_string(m["v"].i())+"/"+p] = std::make_shared<const std::string>(std::move(d)); } if (!whole) { std::cerr << "Incomplete update, not serving it: " << plat << "\n"; continue; } served.merge(set); newest[plat] = m["v"].i(); std::cout << "Update: " << plat << " version " << newest[plat] << "\n"; } }
  std::signal(SIGINT, [](int) { quit = 1; }); std::signal(SIGTERM, [](int) { quit = 1; }); std::signal(SIGPIPE, SIG_IGN);
  J save; std::string text; if (readFile(file, text) && !J::parse(text, save)) { std::cerr << "Save could not be read, server not started: " << file << "\n"; return 1; }
  int ls = socket(AF_INET, SOCK_STREAM, 0), on = 1; setsockopt(ls, SOL_SOCKET, SO_REUSEADDR, &on, sizeof on); sockaddr_in a{}; a.sin_family = AF_INET; a.sin_port = htons(atoi(port.c_str()));
  if (inet_pton(AF_INET, host.c_str(), &a.sin_addr) != 1 || bind(ls, (sockaddr*)&a, sizeof a) || listen(ls, 32)) { std::cerr << "Could not open port: " << host << ":" << port << "\n"; return 1; }
  fcntl(ls, F_SETFL, O_NONBLOCK);
  std::map<int, Peer> peers; int next = 1;
  sim::Hub hub({[&](int id, const J& m) { auto it = peers.find(id); if (it == peers.end() || it->second.dead) return; if (it->second.out.size() > 1000000) { it->second.dead = true; return; } it->second.out += net::frame(1, m.str(), false); }, nowMs, rnd}, save);
  const ads::Config ad{env("AYET_KEY", ""), env("AYET_PLACEMENT", ""), env("AYET_ADSLOT", ""), env("AYET_ADSLOT_ID", ""), atoi(env("AD_GEMS", "100").c_str())}; if (ad.on()) hub.adGems = ad.gems; std::cout << (ad.on() ? "Rewarded video on\n" : "Rewarded video off, needs AYET_KEY, AYET_PLACEMENT and AYET_ADSLOT\n");
  const std::string adDir = (std::filesystem::path(file).parent_path()/"ads").string()+"/";   // ads.txt from the network, head.html for a consent banner
  auto store = [&] { if (!hub.dirty()) return; auto dir = std::filesystem::path(file).parent_path(); std::error_code ec; if (!dir.empty()) std::filesystem::create_directories(dir, ec); if (writeFile(file, hub.save().str())) hub.saved(); else std::cerr << "Could not write save: " << file << "\n"; };
  std::cout << "Game ready: http://" << (host == "0.0.0.0" ? "localhost" : host) << ":" << port << std::endl;
  double tick = nowMs(), stored = tick;
  while (!quit) {
    std::vector<pollfd> f{{ls, POLLIN, 0}}; std::vector<int> ids; for (auto& [id, p] : peers) { f.push_back({p.fd, short(POLLIN|(p.out.empty() && !p.file ? 0 : POLLOUT)), 0}); ids.push_back(id); }
    ::poll(f.data(), f.size(), std::max(0, int(tick+66-nowMs()))); const double now = nowMs();
    if (f[0].revents) for (int c; (c = accept(ls, nullptr, nullptr)) >= 0;) { if (peers.size() >= 80) { ::close(c); continue; } net::setup(c); Peer p{c}; p.last = p.beat = now; peers.emplace(next++, std::move(p)); }
    for (size_t k = 0; k < ids.size(); k++) if (f[k+1].revents & (POLLIN|POLLHUP|POLLERR)) { Peer& p = peers.at(ids[k]); char b[8192];
      for (int r = 0; r < 8; r++) { ssize_t n = recv(p.fd, b, sizeof b, 0); if (n > 0) { p.in.append(b, n); continue; } if (n == 0 || (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR)) p.dead = true; break; }
      if (!p.ws && !p.bye) { size_t e = p.in.find("\r\n\r\n"); if (e == std::string::npos) { if (p.in.size() > 8192) p.dead = true; continue; }
        const std::string h = p.in.substr(0, e+2), path = h.substr(0, 4) == "GET " ? h.substr(4, h.find_first_of(" ?", 4)-4) : ""; const size_t qm = h.find('?', 4), sp = h.find(' ', 4); const std::string qs = qm < sp ? h.substr(qm+1, sp-qm-1) : ""; p.in.erase(0, e+4); auto reply = [&](const char* code, const char* type, const std::string& body) { p.out += std::string("HTTP/1.1 ")+code+"\r\nContent-Type: "+type+"; charset=utf-8\r\nCache-Control: no-store\r\nConnection: close\r\nContent-Length: "+std::to_string(body.size())+"\r\n\r\n"+body; p.bye = true; }; const std::string key = header(h, "sec-websocket-key"), o = header(h, "origin"), hs = header(h, "host"); int live = 0; for (auto& q : peers) live += q.second.ws;
        if (path == "/ws") { if (key.empty() || hs.empty() || (o != "http://"+hs && o != "https://"+hs) || live >= 60) { p.out += "HTTP/1.1 403 Forbidden\r\nConnection: close\r\n\r\n"; p.bye = true; } else { p.out += "HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: "+net::acceptKey(key)+"\r\n\r\n"; p.ws = true; } }
        else if (auto f = served.find(path); f != served.end()) { p.out += "HTTP/1.1 200 OK\r\nContent-Type: application/octet-stream\r\nCache-Control: "+std::string(path.ends_with("manifest.json") ? "no-store" : "public, max-age=31536000, immutable")+"\r\nConnection: close\r\nContent-Length: "+std::to_string(f->second->size())+"\r\n\r\n"; p.file = f->second; p.bye = true; }
        else if (path == "/ads.txt") { std::string t; const bool ok = readFile(adDir+"ads.txt", t); reply(ok ? "200 OK" : "404 Not Found", "text/plain", t); }
        else if (path == "/ads" && ad.on()) { auto q = ads::query(qs); std::string head; readFile(adDir+"head.html", head); if (ads::goodId(q["u"])) reply("200 OK", "text/html", ads::page(ad, q["u"], head)); else reply("400 Bad Request", "text/plain", "Open this page from the store in the game."); }
        else if (path == "/ads/reward" && ad.on()) { auto q = ads::query(qs); if (!ads::genuine(q, ad.key, header(h, "x-ayetstudios-security-hash"))) reply("403 Forbidden", "text/plain", "imza"); else { const bool ours = ad.slotId.empty() || q["slot"] == ad.slotId; const bool ok = ours && atof(q["amount"].c_str()) > 0 && hub.reward(q["uid"], q["tx"]); std::cout << "Video reward: " << (ok ? "paid" : "not paid") << std::endl; if (ok) store(); reply("200 OK", "text/plain", "ok"); } }
        else if (path == "/health" || (web.empty() && path == "/")) { std::string body = "{\"status\":\"ok\",\"service\":\"underlands-server\"}"; p.out += "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nCache-Control: no-cache\r\nConnection: close\r\nContent-Length: "+std::to_string(body.size())+"\r\n\r\n"+body; p.bye = true; }
        else { std::string page, body; if (!web.empty()) { if (path == "/" || path == "/index.html") page = "index.html"; else if (path == "/rig.html") page = "rig.html"; } bool ok = !page.empty() && readFile(web+"/"+page, body); p.out += std::string(ok ? "HTTP/1.1 200 OK" : "HTTP/1.1 404 Not Found")+"\r\nContent-Type: text/html; charset=utf-8\r\nCache-Control: no-cache\r\nConnection: close\r\nContent-Length: "+std::to_string(body.size())+"\r\n\r\n"+body; p.bye = true; } }
      int op; std::string body; while (p.ws && !p.dead) { int r = net::unframe(p.in, op, body, 4096, true); if (r < 0) p.dead = true; if (r <= 0) break; p.alive = true;   // clients only ever send short, whole frames
        if (op == 8) { p.dead = true; break; } if (op == 9) { p.out += net::frame(10, body, false); continue; } if (op != 1) continue;
        p.budget = std::min(80., p.budget+(now-p.last)*.06); p.last = now; J m; if (--p.budget < 0 || !J::parse(body, m) || m.t != J::Obj) { p.dead = true; break; } if (m["t"].s == "hi") if (auto v = newest.find(m["plat"].s); v != newest.end()) p.out += net::frame(1, J::obj({{"t","ver"}, {"v",v->second}}).str(), false); hub.handle(ids[k], m); } }
    if (now-tick >= 66) { tick = now; hub.tick(); }
    if (now-stored >= 5000) { stored = now; store(); }
    for (auto& [id, p] : peers) { if (p.ws ? now-p.beat > 20000 : now-p.beat > 10000) { if (!p.ws || !p.alive) p.dead = true; p.alive = false; p.beat = now; if (p.ws) p.out += net::frame(9, "", false); }
      while (!p.dead && !p.out.empty()) { ssize_t n = ::send(p.fd, p.out.data(), p.out.size(), MSG_NOSIGNAL); if (n > 0) p.out.erase(0, n); else { if (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR) p.dead = true; break; } }
      if (p.file && p.out.empty()) while (!p.dead) { if (p.sent >= p.file->size()) { p.file = nullptr; break; } ssize_t n = ::send(p.fd, p.file->data()+p.sent, std::min<size_t>(p.file->size()-p.sent, 262144), MSG_NOSIGNAL); if (n > 0) { p.sent += n; p.beat = now; } else { if (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR) p.dead = true; break; } }
      if (p.bye && p.out.empty() && !p.file) p.dead = true; }
    for (auto it = peers.begin(); it != peers.end();) if (it->second.dead) { int id = it->first; ::close(it->second.fd); it = peers.erase(it); hub.leave(id); } else ++it;
  }
  store(); return 0;
}
