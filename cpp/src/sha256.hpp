// SHA-256 and HMAC, so that the server needs no extra library.
#pragma once
#include <cstdint>
#include <cstdio>
#include <string>
namespace sha {
inline std::string raw(std::string s) {
  static const uint32_t K[64] = {0x428a2f98,0x71374491,0xb5c0fbcf,0xe9b5dba5,0x3956c25b,0x59f111f1,0x923f82a4,0xab1c5ed5,0xd807aa98,0x12835b01,0x243185be,0x550c7dc3,0x72be5d74,0x80deb1fe,0x9bdc06a7,0xc19bf174,0xe49b69c1,0xefbe4786,0x0fc19dc6,0x240ca1cc,0x2de92c6f,0x4a7484aa,0x5cb0a9dc,0x76f988da,0x983e5152,0xa831c66d,0xb00327c8,0xbf597fc7,0xc6e00bf3,0xd5a79147,0x06ca6351,0x14292967,0x27b70a85,0x2e1b2138,0x4d2c6dfc,0x53380d13,0x650a7354,0x766a0abb,0x81c2c92e,0x92722c85,0xa2bfe8a1,0xa81a664b,0xc24b8b70,0xc76c51a3,0xd192e819,0xd6990624,0xf40e3585,0x106aa070,0x19a4c116,0x1e376c08,0x2748774c,0x34b0bcb5,0x391c0cb3,0x4ed8aa4a,0x5b9cca4f,0x682e6ff3,0x748f82ee,0x78a5636f,0x84c87814,0x8cc70208,0x90befffa,0xa4506ceb,0xbef9a3f7,0xc67178f2};
  uint32_t h[8] = {0x6a09e667,0xbb67ae85,0x3c6ef372,0xa54ff53a,0x510e527f,0x9b05688c,0x1f83d9ab,0x5be0cd19}; const uint64_t bits = s.size()*8; s += char(0x80); while (s.size()%64 != 56) s += char(0); for (int i = 7; i >= 0; i--) s += char(bits>>(i*8));
  auto rr = [](uint32_t v, int n) { return v>>n | v<<(32-n); };
  for (size_t o = 0; o < s.size(); o += 64) { uint32_t w[64], v[8]; for (int i = 0; i < 16; i++) { w[i] = 0; for (int j = 0; j < 4; j++) w[i] = w[i]<<8 | (unsigned char)s[o+i*4+j]; } for (int i = 16; i < 64; i++) w[i] = w[i-16]+(rr(w[i-15],7)^rr(w[i-15],18)^w[i-15]>>3)+w[i-7]+(rr(w[i-2],17)^rr(w[i-2],19)^w[i-2]>>10); for (int i = 0; i < 8; i++) v[i] = h[i];
    for (int i = 0; i < 64; i++) { const uint32_t a = v[7]+(rr(v[4],6)^rr(v[4],11)^rr(v[4],25))+((v[4]&v[5])^(~v[4]&v[6]))+K[i]+w[i], b = (rr(v[0],2)^rr(v[0],13)^rr(v[0],22))+((v[0]&v[1])^(v[0]&v[2])^(v[1]&v[2])); for (int j = 7; j; j--) v[j] = v[j-1]; v[4] += a; v[0] = a+b; } for (int i = 0; i < 8; i++) h[i] += v[i]; }
  std::string r; for (uint32_t v : h) for (int i = 3; i >= 0; i--) r += char(v>>(i*8)); return r; }
inline std::string hex(const std::string& s) { std::string r; char b[3]; for (unsigned char c : s) { snprintf(b, 3, "%02x", c); r += b; } return r; }
inline std::string hmac(std::string key, const std::string& m) { if (key.size() > 64) key = raw(key); key.resize(64); std::string a = key, b = key; for (char& c : a) c ^= 0x36; for (char& c : b) c ^= 0x5c; return hex(raw(b+raw(a+m))); }
inline std::string hmacRaw(std::string key, const std::string& m) { if (key.size() > 64) key = raw(key); key.resize(64); std::string a = key, b = key; for (char& c : a) c ^= 0x36; for (char& c : b) c ^= 0x5c; return raw(b+raw(a+m)); }
// PBKDF2, one block
inline std::string slow(const std::string& pass, const std::string& salt, int rounds) { std::string u = hmacRaw(pass, salt+std::string("\0\0\0\1", 4)), r = u; for (int i = 1; i < rounds; i++) { u = hmacRaw(pass, u); for (size_t k = 0; k < r.size(); k++) r[k] ^= u[k]; } return hex(r); }
}
