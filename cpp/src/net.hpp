// Sockets, WebSocket framing and file helpers (macOS, Linux and Windows).
#pragma once
#include <cerrno>
#include <chrono>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <random>
#include <sstream>
#include <string>
#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <winsock2.h>
#include <ws2tcpip.h>
#include <io.h>
#define access _access
#ifndef R_OK
#define R_OK 4
#endif
namespace net {
inline void wsaInit() { static bool ok = [] { WSADATA w{}; return WSAStartup(MAKEWORD(2, 2), &w) == 0; }(); (void)ok; }
inline int sockClose(SOCKET s) { return closesocket(s); }
inline bool sockWouldBlock() { int e = WSAGetLastError(); return e == WSAEWOULDBLOCK || e == WSAEINPROGRESS || e == WSAEINTR; }
}
#else
#include <arpa/inet.h>
#include <fcntl.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
namespace net {
using SOCKET = int;
inline void wsaInit() {}
inline int sockClose(int s) { return ::close(s); }
inline bool sockWouldBlock() { return errno == EAGAIN || errno == EWOULDBLOCK || errno == EINPROGRESS || errno == EINTR; }
}
#endif
#ifdef UNDERLANDS_TLS
#include <openssl/err.h>
#include <openssl/ssl.h>
#if defined(__APPLE__)
#include <TargetConditionals.h>
#if TARGET_OS_IPHONE
#include <CoreFoundation/CoreFoundation.h>
#include <Security/Security.h>
#endif
#endif
#endif

inline double nowMs() { return double(std::chrono::duration_cast<std::chrono::milliseconds>(std::chrono::system_clock::now().time_since_epoch()).count()); }
inline double rnd() { static std::mt19937 g{std::random_device{}()}; return std::uniform_real_distribution<double>(0, 1)(g); }
inline bool readFile(const std::string& p, std::string& out) { std::ifstream f(p, std::ios::binary); if (!f) return false; std::stringstream s; s << f.rdbuf(); out = s.str(); return true; }
// write next to the target, then swap, so a crash never leaves half a save
inline bool writeFile(const std::string& p, const std::string& s) { { std::ofstream f(p+".tmp", std::ios::binary); if (!f.write(s.data(), s.size()) || !f.flush()) return false; } return rename((p+".tmp").c_str(), p.c_str()) == 0; }

namespace net {
inline std::string sha1(std::string s) {
  uint32_t h[5] = {0x67452301,0xEFCDAB89,0x98BADCFE,0x10325476,0xC3D2E1F0}; uint64_t bits = s.size()*8; s += char(0x80); while (s.size()%64 != 56) s += char(0); for (int i = 7; i >= 0; i--) s += char(bits>>(i*8));
  auto rol = [](uint32_t v, int n) { return v<<n | v>>(32-n); };
  for (size_t o = 0; o < s.size(); o += 64) { uint32_t w[80]; for (int i = 0; i < 16; i++) w[i] = uint32_t((unsigned char)s[o+i*4])<<24 | uint32_t((unsigned char)s[o+i*4+1])<<16 | uint32_t((unsigned char)s[o+i*4+2])<<8 | (unsigned char)s[o+i*4+3]; for (int i = 16; i < 80; i++) w[i] = rol(w[i-3]^w[i-8]^w[i-14]^w[i-16], 1);
    uint32_t a = h[0], b = h[1], c = h[2], d = h[3], e = h[4]; for (int i = 0; i < 80; i++) { uint32_t f = i<20 ? (b&c)|(~b&d) : i<40 ? b^c^d : i<60 ? (b&c)|(b&d)|(c&d) : b^c^d, k = i<20 ? 0x5A827999 : i<40 ? 0x6ED9EBA1 : i<60 ? 0x8F1BBCDC : 0xCA62C1D6, t = rol(a, 5)+f+e+k+w[i]; e = d; d = c; c = rol(b, 30); b = a; a = t; } h[0] += a; h[1] += b; h[2] += c; h[3] += d; h[4] += e; }
  std::string r; for (uint32_t v : h) for (int i = 3; i >= 0; i--) r += char(v>>(i*8)); return r;
}
inline std::string base64(const std::string& s) { static const char* A = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/"; std::string r; for (size_t i = 0; i < s.size(); i += 3) { uint32_t v = (unsigned char)s[i]<<16 | (i+1 < s.size() ? (unsigned char)s[i+1]<<8 : 0) | (i+2 < s.size() ? (unsigned char)s[i+2] : 0); r += A[v>>18&63]; r += A[v>>12&63]; r += i+1 < s.size() ? A[v>>6&63] : '='; r += i+2 < s.size() ? A[v&63] : '='; } return r; }
inline std::string acceptKey(const std::string& k) { return base64(sha1(k+"258EAFA5-E914-47DA-95CA-C5AB0DC85B11")); }
inline void setup(SOCKET fd) {
#ifdef _WIN32
  u_long mode = 1; ioctlsocket(fd, FIONBIO, &mode);
  char on = 1; setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &on, sizeof on);
#else
  fcntl(fd, F_SETFL, fcntl(fd, F_GETFL)|O_NONBLOCK); int on = 1; setsockopt(fd, IPPROTO_TCP, TCP_NODELAY, &on, sizeof on);
#ifdef SO_NOSIGPIPE
  setsockopt(fd, SOL_SOCKET, SO_NOSIGPIPE, &on, sizeof on);
#endif
#endif
}
#ifndef MSG_NOSIGNAL
#define MSG_NOSIGNAL 0
#endif
inline std::string frame(int op, const std::string& d, bool mask) {
  std::string r; r += char(128|op); size_t n = d.size(); int m = mask ? 128 : 0; if (n < 126) r += char(m|n); else if (n < 65536) { r += char(m|126); r += char(n>>8); r += char(n); } else { r += char(m|127); for (int i = 7; i >= 0; i--) r += char(uint64_t(n)>>(i*8)); }
  if (!mask) return r+d; static std::random_device rd; uint32_t k = rd(); char b[4]; memcpy(b, &k, 4); r.append(b, 4); for (size_t i = 0; i < n; i++) r += char(d[i]^b[i&3]); return r;
}
// takes one whole frame off the front of buf: 1 = got one, 0 = need more, -1 = not acceptable
inline int unframe(std::string& buf, int& op, std::string& body, size_t limit, bool wantMask) {
  if (buf.size() < 2) return 0; auto u = [&](size_t i) { return (unsigned char)buf[i]; }; op = u(0)&15; bool masked = u(1)&128; uint64_t n = u(1)&127; size_t o = 2;
  if (!(u(0)&128) || masked != wantMask) return -1;
  if (n == 126) { if (buf.size() < 4) return 0; n = u(2)<<8|u(3); o = 4; } else if (n == 127) { if (buf.size() < 10) return 0; n = 0; for (int i = 2; i < 10; i++) n = n<<8|u(i); o = 10; }
  if (n > limit) return -1; size_t m = masked ? 4 : 0; if (buf.size() < o+m+n) return 0;
  body = buf.substr(o+m, n); if (masked) for (size_t i = 0; i < n; i++) body[i] ^= buf[o+(i&3)]; buf.erase(0, o+m+n); return 1;
}

#ifdef UNDERLANDS_TLS
#if defined(__APPLE__) && TARGET_OS_IPHONE
inline int iosVerifyCert(X509_STORE_CTX* store, void*) {
  SSL* ssl = static_cast<SSL*>(X509_STORE_CTX_get_ex_data(store, SSL_get_ex_data_X509_STORE_CTX_idx()));
  const char* host = ssl ? SSL_get_servername(ssl, TLSEXT_NAMETYPE_host_name) : nullptr;
  STACK_OF(X509)* chain = X509_STORE_CTX_get0_untrusted(store);
  if (!chain || sk_X509_num(chain) <= 0) return 0;
  CFMutableArrayRef arr = CFArrayCreateMutable(kCFAllocatorDefault, 0, &kCFTypeArrayCallBacks);
  if (!arr) return 0;
  for (int i = 0; i < sk_X509_num(chain); i++) {
    unsigned char* der = nullptr;
    int len = i2d_X509(sk_X509_value(chain, i), &der);
    if (len > 0 && der) {
      CFDataRef data = CFDataCreate(kCFAllocatorDefault, der, len);
      OPENSSL_free(der);
      SecCertificateRef cert = data ? SecCertificateCreateWithData(kCFAllocatorDefault, data) : nullptr;
      if (data) CFRelease(data);
      if (cert) { CFArrayAppendValue(arr, cert); CFRelease(cert); }
    }
  }
  CFStringRef cfh = host ? CFStringCreateWithCString(kCFAllocatorDefault, host, kCFStringEncodingUTF8) : nullptr;
  SecPolicyRef pol = SecPolicyCreateSSL(true, cfh);
  SecTrustRef t = nullptr;
  bool ok = CFArrayGetCount(arr) > 0 && pol && SecTrustCreateWithCertificates(arr, pol, &t) == errSecSuccess && t && SecTrustEvaluateWithError(t, nullptr);
  if (t) CFRelease(t);
  if (pol) CFRelease(pol);
  if (cfh) CFRelease(cfh);
  CFRelease(arr);
  return ok ? 1 : 0;
}
#endif
// the system's list of certificate authorities, wherever this machine keeps it
inline bool trust(SSL_CTX* c) {
  SSL_CTX_set_default_verify_paths(c);
  for (const char* p : {"/etc/ssl/cert.pem", "/etc/ssl/certs/ca-certificates.crt"}) if (access(p, R_OK) == 0) SSL_CTX_load_verify_locations(c, p, nullptr);
  ERR_clear_error();
  SSL_CTX_set_verify(c, SSL_VERIFY_PEER, nullptr);
#if defined(__APPLE__) && TARGET_OS_IPHONE
  SSL_CTX_set_cert_verify_callback(c, iosVerifyCert, nullptr);
#endif
  return true;
}
#endif
// WebSocket client, polled once a frame; never blocks after the address lookup
class Client {
 public:
  enum S { Closed, Connecting, TlsShaking, Shaking, Open } st = Closed;
  ~Client() { close(); }
  void close() {
#ifdef UNDERLANDS_TLS
    if (ssl) { SSL_shutdown(ssl); SSL_free(ssl); ssl = nullptr; }
    if (ctx) { SSL_CTX_free(ctx); ctx = nullptr; }
#endif
    if (fd != SOCKET(-1)) sockClose(fd);
    fd = SOCKET(-1); st = Closed; in.clear(); outb.clear(); tls = false;
  }
  bool start(const std::string& host, const std::string& port, bool useTls = false) {
    close(); wsaInit(); tls = useTls || port == "443";
#ifndef UNDERLANDS_TLS
    if (tls) return false;
#endif
    addrinfo hint{}, *res = nullptr; hint.ai_socktype = SOCK_STREAM; hint.ai_family = AF_UNSPEC; if (getaddrinfo(host.c_str(), port.c_str(), &hint, &res) || !res) return false;
    fd = socket(res->ai_family, res->ai_socktype, res->ai_protocol); if (fd == SOCKET(-1)) { freeaddrinfo(res); return false; } setup(fd); int r = connect(fd, res->ai_addr, int(res->ai_addrlen)); bool ok = r == 0 || sockWouldBlock(); freeaddrinfo(res); if (!ok) { close(); return false; }
    std::string k; for (int i = 0; i < 16; i++) k += char(rnd()*256); key = base64(k);
    std::string h = ((tls && port == "443") || (!tls && port == "80")) ? host : host+":"+port;
    std::string origin = (tls ? "https://" : "http://") + h;
    srvHost = host; begun = nowMs(); st = Connecting;
    hello = "GET /ws HTTP/1.1\r\nHost: "+h+"\r\nOrigin: "+origin+"\r\nUpgrade: websocket\r\nConnection: Upgrade\r\nSec-WebSocket-Version: 13\r\nSec-WebSocket-Key: "+key+"\r\n\r\n"; return true;
  }
  void send(const std::string& s) { if (st == Open) { outb += frame(1, s, true); flush(); } }
  template <class F> void poll(F got) {
    if (st == Closed) return; if (st != Open && nowMs()-begun > 6000) return close();
    if (st == Connecting) {
#ifdef _WIN32
      WSAPOLLFD p{fd, POLLOUT, 0}; if (WSAPoll(&p, 1, 0) <= 0) return;
      int e = 0; socklen_t l = sizeof e; getsockopt(fd, SOL_SOCKET, SO_ERROR, reinterpret_cast<char*>(&e), &l); if (e) return close();
#else
      pollfd p{fd, POLLOUT, 0}; if (::poll(&p, 1, 0) <= 0) return;
      int e = 0; socklen_t l = sizeof e; getsockopt(fd, SOL_SOCKET, SO_ERROR, &e, &l); if (e) return close();
#endif
#ifdef UNDERLANDS_TLS
      if (tls) {
        ctx = SSL_CTX_new(TLS_client_method());
        if (!ctx || !trust(ctx)) return close();
        ssl = SSL_new(ctx);
        if (!ssl) return close();
        SSL_set_tlsext_host_name(ssl, srvHost.c_str());
        SSL_set1_host(ssl, srvHost.c_str());
        SSL_set_fd(ssl, fd);
        st = TlsShaking;
      } else
#endif
      { st = Shaking; outb = hello; }
    }
#ifdef UNDERLANDS_TLS
    if (st == TlsShaking) {
      int r = SSL_connect(ssl);
      if (r == 1) { st = Shaking; outb = hello; }
      else { int err = SSL_get_error(ssl, r); if (err != SSL_ERROR_WANT_READ && err != SSL_ERROR_WANT_WRITE) return close(); return; }
    }
#endif
    flush(); if (st == Closed) return; char b[16384]; bool gone = false;
    for (;;) {
#ifdef UNDERLANDS_TLS
      if (tls) {
        int n = SSL_read(ssl, b, sizeof b);
        if (n > 0) { in.append(b, n); continue; }
        int err = SSL_get_error(ssl, n);
        if (err != SSL_ERROR_WANT_READ && err != SSL_ERROR_WANT_WRITE) gone = true;
        break;
      }
#endif
      long long n = recv(fd, b, sizeof b, 0); if (n > 0) { in.append(b, size_t(n)); continue; } if (n == 0 || !sockWouldBlock()) gone = true; break;
    }
    if (st == Shaking) { size_t e = in.find("\r\n\r\n"); if (e != std::string::npos) { std::string h = in.substr(0, e+2); in.erase(0, e+4); if (h.compare(0, 12, "HTTP/1.1 101") || h.find(acceptKey(key)) == std::string::npos) return close(); st = Open; } }
    int op; std::string body; while (st == Open) { int r = unframe(in, op, body, 4<<20, false); if (r < 0) return close(); if (!r) break; if (op == 8) return close(); if (op == 9) outb += frame(10, body, true); if (op == 1) got(body); }
    if (gone) close(); else flush();
  }
 private:
  void flush() {
    while (!outb.empty()) {
#ifdef UNDERLANDS_TLS
      if (tls) {
        int n = SSL_write(ssl, outb.data(), int(outb.size()));
        if (n <= 0) { int err = SSL_get_error(ssl, n); if (err != SSL_ERROR_WANT_READ && err != SSL_ERROR_WANT_WRITE) close(); return; }
        outb.erase(0, n); continue;
      }
#endif
      long long n = ::send(fd, outb.data(), int(outb.size()), MSG_NOSIGNAL); if (n <= 0) { if (!sockWouldBlock()) close(); return; } outb.erase(0, size_t(n));
    }
  }
  SOCKET fd = SOCKET(-1); bool tls = false; std::string in, outb, key, hello, srvHost; double begun = 0;
#ifdef UNDERLANDS_TLS
  SSL_CTX* ctx = nullptr; SSL* ssl = nullptr;
#endif
};
}
