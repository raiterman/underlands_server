// Self-update. The game server names the newest version; the game fetches the files that changed,
// checks every one against the SHA-256 in the list and starts the new version from the user's own
// settings folder. The installed app is never touched, so a bad version can always fall back to it.
#pragma once
#include "json.hpp"
#include "net.hpp"
#include <atomic>
#include <cstdlib>
#include <filesystem>
#include <memory>
#include <thread>
#include <vector>
#include <openssl/evp.h>
#ifndef UNDERLANDS_BUILD
#define UNDERLANDS_BUILD 0
#endif
#if defined(__APPLE__) && defined(__aarch64__)
#define UNDERLANDS_PLATFORM "macos-arm64"
#elif defined(__APPLE__)
#define UNDERLANDS_PLATFORM "macos-x64"
#else
#define UNDERLANDS_PLATFORM "linux-x64"
#endif

namespace update {
namespace fs = std::filesystem;
inline std::string sha256(const std::string& s) { unsigned char h[EVP_MAX_MD_SIZE]; unsigned n = 0; EVP_Digest(s.data(), s.size(), h, &n, EVP_sha256(), nullptr); std::string r; char b[3]; for (unsigned i = 0; i < n; i++) { snprintf(b, 3, "%02x", h[i]); r += b; } return r; }
// plain relative names only, nothing that could climb out of the folder
inline bool safePath(const std::string& p) { if (p.empty() || p.size() > 120 || p[0] == '/' || p[0] == '.' || p.find("..") != std::string::npos || p.find("//") != std::string::npos) return false; for (char c : p) if (!isalnum((unsigned char)c) && !strchr("._-/", c)) return false; return true; }

// One GET. Waits in short steps so that quitting never hangs on it.
struct Http {
  int fd = -1; SSL_CTX* ctx = nullptr; SSL* ssl = nullptr; const std::atomic<bool>& stop; std::atomic<double>* got; explicit Http(const std::atomic<bool>& s, std::atomic<double>* g) : stop(s), got(g) {}
  Http(const Http&) = delete; ~Http() { if (ssl) SSL_free(ssl); if (ctx) SSL_CTX_free(ctx); if (fd >= 0) ::close(fd); }
  bool wait(short ev, int ms) { for (int t = 0; t < ms && !stop; t += 100) { pollfd p{fd, ev, 0}; if (::poll(&p, 1, 100) > 0) return true; } return false; }
  bool tlsWait(int r) { const int e = SSL_get_error(ssl, r); return e == SSL_ERROR_WANT_READ ? wait(POLLIN, 15000) : e == SSL_ERROR_WANT_WRITE ? wait(POLLOUT, 15000) : false; }
  bool open(const std::string& host, const std::string& port, bool tls) {
    addrinfo hint{}, *res = nullptr; hint.ai_socktype = SOCK_STREAM; if (getaddrinfo(host.c_str(), port.c_str(), &hint, &res)) return false;
    for (addrinfo* a = res; a && !stop; a = a->ai_next) { fd = socket(a->ai_family, a->ai_socktype, a->ai_protocol); if (fd < 0) continue; net::setup(fd); int e = 0; socklen_t l = sizeof e; if (connect(fd, a->ai_addr, a->ai_addrlen) == 0 || (errno == EINPROGRESS && wait(POLLOUT, 6000) && !getsockopt(fd, SOL_SOCKET, SO_ERROR, &e, &l) && !e)) break; ::close(fd); fd = -1; }
    freeaddrinfo(res); if (fd < 0) return false; if (!tls) return true; ctx = SSL_CTX_new(TLS_client_method()); if (!ctx || !net::trust(ctx)) return false; ssl = SSL_new(ctx); if (!ssl) return false; SSL_set_tlsext_host_name(ssl, host.c_str()); if (!SSL_set1_host(ssl, host.c_str())) return false; SSL_set_fd(ssl, fd);
    for (int r; (r = SSL_connect(ssl)) != 1;) if (!tlsWait(r)) return false; return true; }
  bool send(const std::string& s) { for (size_t o = 0; o < s.size();) { if (ssl) { int n = SSL_write(ssl, s.data()+o, int(s.size()-o)); if (n > 0) o += n; else if (!tlsWait(n)) return false; } else { ssize_t n = ::send(fd, s.data()+o, s.size()-o, MSG_NOSIGNAL); if (n > 0) o += n; else if ((errno != EAGAIN && errno != EINTR) || !wait(POLLOUT, 15000)) return false; } } return true; }
  int read(char* b, int n) { for (;;) { if (stop) return -1; if (ssl) { int r = SSL_read(ssl, b, n); if (r > 0) return r; if (SSL_get_error(ssl, r) == SSL_ERROR_ZERO_RETURN) return 0; if (!tlsWait(r)) return -1; } else { ssize_t r = recv(fd, b, n, 0); if (r >= 0) return int(r); if ((errno != EAGAIN && errno != EINTR) || !wait(POLLIN, 15000)) return -1; } } }
};
inline bool get(const std::string& host, const std::string& port, bool tls, const std::string& path, size_t limit, std::string& body, const std::atomic<bool>& stop, std::atomic<double>* got = nullptr) {
  Http h(stop, got); const std::string name = port == (tls ? "443" : "80") ? host : host+":"+port; if (!h.open(host, port, tls) || !h.send("GET "+path+" HTTP/1.1\r\nHost: "+name+"\r\nUser-Agent: Underlands\r\nAccept: */*\r\nAccept-Encoding: identity\r\nConnection: close\r\n\r\n")) return false;
  std::string in; char b[65536]; size_t head = 0, want = std::string::npos; bool chunked = false;
  for (;;) { const int n = h.read(b, sizeof b); if (n < 0) return false; if (!n) break; in.append(b, n); if (got && head) *got += n; if (in.size() > limit+limit/8+65536) return false;
    if (!head) { const size_t e = in.find("\r\n\r\n"); if (e == std::string::npos) { if (in.size() > 65536) return false; continue; } if (in.compare(0, 5, "HTTP/") || in.compare(8, 5, " 200 ")) return false; std::string l = in.substr(0, e+2); for (char& c : l) c = char(tolower((unsigned char)c)); chunked = l.find("\r\ntransfer-encoding: chunked") != std::string::npos; if (size_t p = l.find("\r\ncontent-length:"); p != std::string::npos) want = strtoull(l.c_str()+p+17, nullptr, 10); head = e+4; }
    if (!chunked && want != std::string::npos && in.size()-head >= want) break; if (chunked && in.size() >= head+5 && in.compare(in.size()-5, 5, "0\r\n\r\n") == 0) break; }
  if (!head) return false; in.erase(0, head); if (!chunked) { body = std::move(in); return want == std::string::npos ? body.size() <= limit : body.size() == want; }
  body.clear(); for (size_t p = 0;;) { const size_t e = in.find("\r\n", p); if (e == std::string::npos) return false; const size_t n = strtoull(in.c_str()+p, nullptr, 16); if (!n) return body.size() <= limit; if (n > in.size() || e+2+n > in.size()) return false; body.append(in, e+2, n); p = e+4+n; } }

class Updater {
 public:
  enum S { Idle, Working, Ready } ; std::atomic<int> st{Idle}, version{0}; std::atomic<double> got{0}, all{1};
  ~Updater() { finish(); }
  void setup(const std::string& prefs, const std::string& here) { root = prefs+"app/"; base = here; }
  void finish() { stop = true; if (job.joinable()) job.join(); }
  // the version downloaded earlier, if it is newer than this one and has not failed to start
  int installed() const { std::string s; if (!readFile(root+"current", s)) return 0; const int v = atoi(s.c_str()); return v > UNDERLANDS_BUILD && !bad(v) && fs::exists(dir(v)+"underlands") ? v : 0; }
  bool bad(int v) const { std::string s; return readFile(root+"bad", s) && atoi(s.c_str()) == v; }
  // a version that never got as far as healthy() is not tried again
  bool prepare(int v) { std::string s; if (readFile(root+"trying", s) && atoi(s.c_str()) == v) { writeFile(root+"bad", std::to_string(v)); std::error_code e; fs::remove(root+"trying", e); return false; } return writeFile(root+"trying", std::to_string(v)); }
  void healthy() { std::string s; std::error_code e; if (readFile(root+"trying", s) && atoi(s.c_str()) == UNDERLANDS_BUILD) { fs::remove(root+"trying", e);
      std::vector<fs::path> old; for (auto it = fs::directory_iterator(root, e); !e && it != fs::directory_iterator(); it.increment(e)) { const std::string n = it->path().filename().string(); if (it->is_directory() && !n.empty() && n.find_first_not_of("0123456789") == std::string::npos && atoi(n.c_str()) < UNDERLANDS_BUILD) old.push_back(it->path()); } for (auto& p : old) fs::remove_all(p, e); } }
  void start(int v, const std::string& host, const std::string& port, bool tls) {
    if (v <= UNDERLANDS_BUILD || st != Idle || bad(v) || nowMs() < next || (!tls && host != "127.0.0.1" && host != "localhost")) return; if (job.joinable()) job.join(); version = v; if (installed() == v) { st = Ready; return; }
    got = 0; all = 1; st = Working; job = std::thread([this, v, host, port, tls] { if (fetch(v, host, port, tls)) st = Ready; else { next = nowMs()+60000; st = Idle; } }); }
  std::string dir(int v) const { return root+std::to_string(v)+"/"; }
 private:
  bool fetch(int v, const std::string& host, const std::string& port, bool tls) {
    const std::string at = std::string("/update/")+UNDERLANDS_PLATFORM+"/"; std::string text; J m; if (!get(host, port, tls, at+"manifest.json", 1<<20, text, stop) || !J::parse(text, m) || m["v"].i() != v) return false;
    double sum = 0; bool exe = false; for (auto& f : m["files"].a) { const double n = f["n"].num(); if (!safePath(f["p"].s) || f["h"].s.size() != 64 || !(n >= 0 && n < 6.4e7)) return false; sum += n; exe |= f["p"].s == "underlands"; } if (!exe || sum > 1.28e8 || m["files"].a.size() > 200) return false; all = std::max(1., sum);
    const std::string tmp = root+"indirilen/"; std::error_code e; fs::remove_all(tmp, e); fs::create_directories(tmp, e); if (e) return false;
    for (auto& f : m["files"].a) { const std::string &p = f["p"].s, &h = f["h"].s; std::string data; const double was = got; if (!(readFile(base+p, data) && sha256(data) == h) && (!get(host, port, tls, at+std::to_string(v)+"/"+p, size_t(f["n"].num()), data, stop, &got) || sha256(data) != h)) return false; got = was+f["n"].num();
      fs::create_directories(fs::path(tmp+p).parent_path(), e); if (e || !writeFile(tmp+p, data)) return false; if (f["x"].yes()) fs::permissions(tmp+p, fs::perms(0755), e); if (e) return false; }
    fs::remove_all(dir(v), e); fs::rename(tmp, dir(v), e); return !e && writeFile(root+"current", std::to_string(v)); }
  std::string root, base; std::thread job; std::atomic<bool> stop{false}; std::atomic<double> next{0};
};
}
