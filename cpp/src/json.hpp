// Small JSON value, parser and writer: enough for the network messages and save files.
#pragma once
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <string>
#include <utility>
#include <vector>

inline void utf8(std::string& s, unsigned c) {
  if (c < 0x80) s += char(c);
  else if (c < 0x800) { s += char(0xC0|c>>6); s += char(0x80|(c&63)); }
  else if (c < 0x10000) { s += char(0xE0|c>>12); s += char(0x80|(c>>6&63)); s += char(0x80|(c&63)); }
  else { s += char(0xF0|c>>18); s += char(0x80|(c>>12&63)); s += char(0x80|(c>>6&63)); s += char(0x80|(c&63)); }
}
// next code point, moving i forward; broken bytes come back as 0xFFFD
inline unsigned next(const std::string& s, size_t& i) {
  unsigned char c = s[i++]; if (c < 0x80) return c;
  int n = c >= 0xF0 && c < 0xF5 ? 3 : c >= 0xE0 && c < 0xF0 ? 2 : c >= 0xC2 && c < 0xE0 ? 1 : 0; if (!n) return 0xFFFD;
  unsigned r = c & (0x3F>>n);
  for (int k = 0; k < n; k++) { if (i >= s.size() || (s[i]&0xC0) != 0x80) return 0xFFFD; r = r<<6 | (s[i++]&63); }
  return r > 0x10FFFF || (r >= 0xD800 && r < 0xE000) ? 0xFFFD : r;
}

struct J {
  enum T { Nul, Bool, Num, Str, Arr, Obj } t = Nul;
  bool b = false; double n = 0; std::string s; std::vector<J> a; std::vector<std::pair<std::string, J>> o;
  J() {} J(bool v) : t(Bool), b(v) {} J(int v) : t(Num), n(v) {} J(double v) : t(Num), n(v) {}
  J(const char* v) : t(Str), s(v) {} J(std::string v) : t(Str), s(std::move(v)) {}
  static J arr() { J j; j.t = Arr; return j; }
  static J obj(std::initializer_list<std::pair<const char*, J>> l = {}) { J j; j.t = Obj; for (auto& p : l) j.o.push_back({p.first, p.second}); return j; }
  static J list(std::initializer_list<J> l) { J j; j.t = Arr; j.a = l; return j; }
  const J& operator[](const char* k) const { static const J none; for (auto& p : o) if (p.first == k) return p.second; return none; }
  void set(const std::string& k, J v) { t = Obj; for (auto& p : o) if (p.first == k) { p.second = std::move(v); return; } o.push_back({k, std::move(v)}); }
  J& push(J v) { t = Arr; a.push_back(std::move(v)); return *this; }
  bool isInt() const { return t == Num && std::floor(n) == n && std::fabs(n) < 2e9; }
  int i(int d = 0) const { return t == Num && std::fabs(n) < 2e9 ? int(n) : d; }
  double num(double d = 0) const { return t == Num ? n : d; }
  bool yes() const { return t == Bool ? b : t == Num ? n != 0 : t == Str ? !s.empty() : t == Arr || t == Obj; }
  explicit operator bool() const { return t != Nul; }

  static void quote(std::string& r, const std::string& s) {
    r += '"'; for (size_t i = 0; i < s.size();) { unsigned c = ::next(s, i); if (c == '"' || c == '\\') { r += '\\'; r += char(c); } else if (c < 32) { char b[8]; snprintf(b, 8, "\\u%04x", c); r += b; } else utf8(r, c); } r += '"'; }
  void dump(std::string& r) const {
    switch (t) {
      case Nul: r += "null"; break; case Bool: r += b ? "true" : "false"; break; case Str: quote(r, s); break;
      case Num: { char q[40]; if (!std::isfinite(n)) r += "null"; else { snprintf(q, 40, std::floor(n) == n && std::fabs(n) < 1e15 ? "%.0f" : "%.10g", n); r += q; } break; }
      case Arr: r += '['; for (size_t i = 0; i < a.size(); i++) { if (i) r += ','; a[i].dump(r); } r += ']'; break;
      case Obj: r += '{'; for (size_t i = 0; i < o.size(); i++) { if (i) r += ','; quote(r, o[i].first); r += ':'; o[i].second.dump(r); } r += '}';
    }
  }
  std::string str() const { std::string r; dump(r); return r; }

  static bool parse(const std::string& s, J& out) { size_t i = 0; if (!val(s, i, out, 0)) return false; ws(s, i); return i == s.size(); }
 private:
  static void ws(const std::string& s, size_t& i) { while (i < s.size() && (s[i] == ' ' || s[i] == '\n' || s[i] == '\t' || s[i] == '\r')) i++; }
  static bool hex4(const std::string& s, size_t& i, unsigned& c) { if (i+4 > s.size()) return false; c = 0; for (int k = 0; k < 4; k++) { char h = s[i++]; int v = h >= '0' && h <= '9' ? h-'0' : h >= 'a' && h <= 'f' ? h-'a'+10 : h >= 'A' && h <= 'F' ? h-'A'+10 : -1; if (v < 0) return false; c = c<<4 | v; } return true; }
  static bool text(const std::string& s, size_t& i, std::string& r) {
    for (i++; i < s.size();) { char c = s[i]; if (c == '"') { i++; return true; } if ((unsigned char)c < 32) return false; if (c != '\\') { r += c; i++; continue; }
      if (++i >= s.size()) return false; c = s[i++]; unsigned u, v;
      switch (c) { case 'n': r += '\n'; break; case 't': r += '\t'; break; case 'r': r += '\r'; break; case 'b': r += '\b'; break; case 'f': r += '\f'; break; case '"': case '\\': case '/': r += c; break;
        case 'u': if (!hex4(s, i, u)) return false; if (u >= 0xD800 && u < 0xDC00 && i+1 < s.size() && s[i] == '\\' && s[i+1] == 'u') { i += 2; if (!hex4(s, i, v)) return false; u = v >= 0xDC00 && v < 0xE000 ? 0x10000+((u-0xD800)<<10)+(v-0xDC00) : 0xFFFD; } else if (u >= 0xD800 && u < 0xE000) u = 0xFFFD; utf8(r, u); break;
        default: return false; } }
    return false; }
  static bool val(const std::string& s, size_t& i, J& v, int depth) {
    ws(s, i); if (i >= s.size() || depth > 32) return false; char c = s[i];
    if (c == '"') { v.t = Str; return text(s, i, v.s); }
    if (c == '[') { v.t = Arr; i++; ws(s, i); if (i < s.size() && s[i] == ']') { i++; return true; } for (;;) { v.a.emplace_back(); if (!val(s, i, v.a.back(), depth+1)) return false; ws(s, i); if (i >= s.size()) return false; if (s[i] == ']') { i++; return true; } if (s[i++] != ',') return false; } }
    if (c == '{') { v.t = Obj; i++; ws(s, i); if (i < s.size() && s[i] == '}') { i++; return true; } for (;;) { ws(s, i); if (i >= s.size() || s[i] != '"') return false; v.o.emplace_back(); if (!text(s, i, v.o.back().first)) return false; ws(s, i); if (i >= s.size() || s[i++] != ':') return false; if (!val(s, i, v.o.back().second, depth+1)) return false; ws(s, i); if (i >= s.size()) return false; if (s[i] == '}') { i++; return true; } if (s[i++] != ',') return false; } }
    auto word = [&](const char* w, size_t n) { if (s.compare(i, n, w)) return false; i += n; return true; };
    if (c == 't') { v = J(true); return word("true", 4); } if (c == 'f') { v = J(false); return word("false", 5); } if (c == 'n') return word("null", 4);
    if (c != '-' && (c < '0' || c > '9')) return false;
    const char* p = s.c_str()+i; char* e; v.t = Num; v.n = strtod(p, &e); if (e == p || !std::isfinite(v.n)) return false; i += e-p; return true; }
};
