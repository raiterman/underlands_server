// Online server. Speaks the same protocol as server.js, so the C++ game and browsers can meet in one world.
// PORT (8123), HOST (127.0.0.1; 0.0.0.0 lets other devices in), DATA (data/world.json), WEB (folder holding index.html)
#include "net.hpp"
#include "sim.hpp"
#include <csignal>
#include <filesystem>
#include <iostream>

static volatile std::sig_atomic_t quit = 0;
static std::string env(const char* k, const char* d) { const char* v = getenv(k); return v && *v ? v : d; }
static std::string lower(std::string s) { for (char& c : s) c = tolower((unsigned char)c); return s; }
static std::string header(const std::string& h, const std::string& k) { size_t p = lower(h).find("\r\n"+k+":"); if (p == std::string::npos) return ""; p += k.size()+3; size_t e = h.find("\r\n", p); while (p < e && h[p] == ' ') p++; return h.substr(p, e-p); }

struct Peer { int fd; std::string in = "", out = ""; bool ws = false, alive = true, dead = false, bye = false; double budget = 80, last = 0, beat = 0; };

int main() {
  const std::string port = env("PORT", "8123"), host = env("HOST", "127.0.0.1"), file = env("DATA", "data/world.json");
  const char* webEnv = getenv("WEB");
  const std::string web = webEnv ? webEnv : "";
  std::signal(SIGINT, [](int) { quit = 1; }); std::signal(SIGTERM, [](int) { quit = 1; }); std::signal(SIGPIPE, SIG_IGN);
  J save; std::string text; if (readFile(file, text) && !J::parse(text, save)) { std::cerr << "Kayıt okunamadı, sunucu başlatılmadı: " << file << "\n"; return 1; }
  int ls = socket(AF_INET, SOCK_STREAM, 0), on = 1; setsockopt(ls, SOL_SOCKET, SO_REUSEADDR, &on, sizeof on); sockaddr_in a{}; a.sin_family = AF_INET; a.sin_port = htons(atoi(port.c_str()));
  if (inet_pton(AF_INET, host.c_str(), &a.sin_addr) != 1 || bind(ls, (sockaddr*)&a, sizeof a) || listen(ls, 32)) { std::cerr << "Port açılamadı: " << host << ":" << port << "\n"; return 1; }
  fcntl(ls, F_SETFL, O_NONBLOCK);
  std::map<int, Peer> peers; int next = 1;
  sim::Hub hub({[&](int id, const J& m) { auto it = peers.find(id); if (it == peers.end() || it->second.dead) return; if (it->second.out.size() > 1000000) { it->second.dead = true; return; } it->second.out += net::frame(1, m.str(), false); }, nowMs, rnd}, save);
  auto store = [&] { if (!hub.dirty()) return; auto dir = std::filesystem::path(file).parent_path(); std::error_code ec; if (!dir.empty()) std::filesystem::create_directories(dir, ec); if (writeFile(file, hub.save().str())) hub.saved(); else std::cerr << "Kayıt yazılamadı: " << file << "\n"; };
  std::cout << "Oyun hazır: http://" << (host == "0.0.0.0" ? "localhost" : host) << ":" << port << std::endl;
  double tick = nowMs(), stored = tick;
  while (!quit) {
    std::vector<pollfd> f{{ls, POLLIN, 0}}; std::vector<int> ids; for (auto& [id, p] : peers) { f.push_back({p.fd, short(POLLIN|(p.out.empty() ? 0 : POLLOUT)), 0}); ids.push_back(id); }
    ::poll(f.data(), f.size(), std::max(0, int(tick+66-nowMs()))); const double now = nowMs();
    if (f[0].revents) for (int c; (c = accept(ls, nullptr, nullptr)) >= 0;) { if (peers.size() >= 80) { ::close(c); continue; } net::setup(c); Peer p{c}; p.last = p.beat = now; peers.emplace(next++, std::move(p)); }
    for (size_t k = 0; k < ids.size(); k++) if (f[k+1].revents & (POLLIN|POLLHUP|POLLERR)) { Peer& p = peers.at(ids[k]); char b[8192];
      for (int r = 0; r < 8; r++) { ssize_t n = recv(p.fd, b, sizeof b, 0); if (n > 0) { p.in.append(b, n); continue; } if (n == 0 || (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR)) p.dead = true; break; }
      if (!p.ws && !p.bye) { size_t e = p.in.find("\r\n\r\n"); if (e == std::string::npos) { if (p.in.size() > 8192) p.dead = true; continue; }
        const std::string h = p.in.substr(0, e+2), path = h.substr(0, 4) == "GET " ? h.substr(4, h.find_first_of(" ?", 4)-4) : ""; p.in.erase(0, e+4); const std::string key = header(h, "sec-websocket-key"), o = header(h, "origin"), hs = header(h, "host"); int live = 0; for (auto& q : peers) live += q.second.ws;
        if (path == "/ws") { if (key.empty() || hs.empty() || (o != "http://"+hs && o != "https://"+hs) || live >= 60) { p.out += "HTTP/1.1 403 Forbidden\r\nConnection: close\r\n\r\n"; p.bye = true; } else { p.out += "HTTP/1.1 101 Switching Protocols\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Accept: "+net::acceptKey(key)+"\r\n\r\n"; p.ws = true; } }
        else if (path == "/health" || (web.empty() && path == "/")) { std::string body = "{\"status\":\"ok\",\"service\":\"underlands-server\"}"; p.out += "HTTP/1.1 200 OK\r\nContent-Type: application/json\r\nCache-Control: no-cache\r\nConnection: close\r\nContent-Length: "+std::to_string(body.size())+"\r\n\r\n"+body; p.bye = true; }
        else { std::string page, body; if (!web.empty()) { if (path == "/" || path == "/index.html") page = "index.html"; else if (path == "/rig.html") page = "rig.html"; } bool ok = !page.empty() && readFile(web+"/"+page, body); p.out += std::string(ok ? "HTTP/1.1 200 OK" : "HTTP/1.1 404 Not Found")+"\r\nContent-Type: text/html; charset=utf-8\r\nCache-Control: no-cache\r\nConnection: close\r\nContent-Length: "+std::to_string(body.size())+"\r\n\r\n"+body; p.bye = true; } }
      int op; std::string body; while (p.ws && !p.dead) { int r = net::unframe(p.in, op, body, 4096, true); if (r < 0) p.dead = true; if (r <= 0) break; p.alive = true;   // clients only ever send short, whole frames
        if (op == 8) { p.dead = true; break; } if (op == 9) { p.out += net::frame(10, body, false); continue; } if (op != 1) continue;
        p.budget = std::min(80., p.budget+(now-p.last)*.06); p.last = now; J m; if (--p.budget < 0 || !J::parse(body, m) || m.t != J::Obj) { p.dead = true; break; } hub.handle(ids[k], m); } }
    if (now-tick >= 66) { tick = now; hub.tick(); }
    if (now-stored >= 5000) { stored = now; store(); }
    for (auto& [id, p] : peers) { if (p.ws ? now-p.beat > 20000 : now-p.beat > 10000) { if (!p.ws || !p.alive) p.dead = true; p.alive = false; p.beat = now; if (p.ws) p.out += net::frame(9, "", false); }
      while (!p.dead && !p.out.empty()) { ssize_t n = ::send(p.fd, p.out.data(), p.out.size(), MSG_NOSIGNAL); if (n > 0) p.out.erase(0, n); else { if (errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR) p.dead = true; break; } } if (p.bye && p.out.empty()) p.dead = true; }
    for (auto it = peers.begin(); it != peers.end();) if (it->second.dead) { int id = it->first; ::close(it->second.fd); it = peers.erase(it); hub.leave(id); } else ++it;
  }
  store(); return 0;
}
