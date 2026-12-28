// SDL helpers: sprite atlas, pixel text, nine-slice panels, synthesised sound.
#pragma once
#include "font_data.hpp"
#include "json.hpp"
#include <SDL.h>
#include <algorithm>
#include <map>
#include <set>
#include <string>
#include <unordered_map>
#include <vector>

using R = SDL_Rect;
inline bool in(const R& r, int x, int y) { return x >= r.x && y >= r.y && x < r.x+r.w && y < r.y+r.h; }

struct Gfx {
  SDL_Renderer* r = nullptr; SDL_Texture* atlas = nullptr; std::unordered_map<std::string, R> spr; std::set<std::string> misty; int P = 2;       // P = screen pixels per HUD pixel
  bool load(const std::string& dir) {
    SDL_Surface* s = SDL_LoadBMP((dir+"atlas.bmp").c_str()); if (!s) return false; atlas = SDL_CreateTextureFromSurface(r, s); SDL_Surface* k = SDL_ConvertSurfaceFormat(s, SDL_PIXELFORMAT_RGBA32, 0); SDL_FreeSurface(s); if (!atlas || !k) return false; SDL_SetTextureBlendMode(atlas, SDL_BLENDMODE_BLEND);
    SDL_RWops* f = SDL_RWFromFile((dir+"atlas.txt").c_str(), "rb"); if (!f) return false; std::string t(size_t(SDL_RWsize(f)), 0); SDL_RWread(f, t.data(), 1, t.size()); SDL_RWclose(f);
    for (size_t i = 0; i < t.size();) { size_t e = t.find('\n', i); if (e == std::string::npos) break; char n[64]; R q; if (sscanf(t.substr(i, e-i).c_str(), "%63s %d %d %d %d", n, &q.x, &q.y, &q.w, &q.h) == 5) { spr[n] = q; if (n[0] == 't' && n[1] == '_') { int c = 0; const Uint32* px = static_cast<const Uint32*>(k->pixels); for (int y = 0; y < q.h; y++) for (int x = 0; x < q.w; x++) { Uint8 r, g, b, a; SDL_GetRGBA(px[(q.y+y)*k->pitch/4+q.x+x], k->format, &r, &g, &b, &a); c += a > 12 && a < 235; } if (c > 40) misty.insert(n); } } i = e+1; } SDL_FreeSurface(k); return !spr.empty(); }
  const R& get(const std::string& n) const { static const R none{0,0,0,0}; auto i = spr.find(n); return i == spr.end() ? none : i->second; }
  void col(unsigned c, int a = 255) { SDL_SetRenderDrawColor(r, c>>16&255, c>>8&255, c&255, a); }
  void fill(int x, int y, int w, int h, unsigned c, int a = 255) { col(c, a); R q{x,y,w,h}; SDL_RenderFillRect(r, &q); }
  void draw(const R& s, int x, int y, int w, int h) { if (!s.w) return; R d{x,y,w,h}; SDL_RenderCopy(r, atlas, &s, &d); }
  void draw(const std::string& n, int x, int y, int k) { const R& s = get(n); draw(s, x, y, s.w*k, s.h*k); }
  void flip(const R& s, int x, int y) { R d{x,y,s.w,s.h}; SDL_RenderCopyEx(r, atlas, &s, &d, 0, nullptr, SDL_FLIP_HORIZONTAL); }
  void alpha(int a) { SDL_SetTextureAlphaMod(atlas, a); } void tint(int v) { SDL_SetTextureColorMod(atlas, v, v, v); }
  void ink(const R& s, int x, int y, int w, int h, int a = 255) { if (!s.w) return; SDL_SetTextureColorMod(atlas, 0, 0, 0); SDL_SetTextureAlphaMod(atlas, a); draw(s, x, y, w, h); SDL_SetTextureAlphaMod(atlas, 255); SDL_SetTextureColorMod(atlas, 255, 255, 255); }
  // skins are 40x40: 4 px borders around a 32x32 texture that repeats, so pixels never stretch
  void panel(const char* skin, const R& d) { const R s = get(std::string("skin_")+skin); if (!s.w || d.w <= 0 || d.h <= 0) return; const int bx = std::min(4, d.w/(2*P)), by = std::min(4, d.h/(2*P)); 
    auto run = [&](int len, int b, auto f) { f(0, b, 0, b*P); for (int o = b*P; o < len-b*P;) { const int left = len-b*P-o, n = std::min(32, (left+P-1)/P), z = std::min(left, n*P); f(4, n, o, z); o += z; } f(40-b, b, len-b*P, b*P); };
    run(d.h, by, [&](int sy, int sh, int y, int h) { run(d.w, bx, [&](int sx, int sw, int x, int w) { draw(R{s.x+sx, s.y+sy, sw, sh}, d.x+x, d.y+y, w, h); }); }); }

  // ---- text: f = screen pixels per font pixel ----
  int small() const { return std::max(1, int(P*.75+.5)); }
  static const Glyph* glyph(unsigned c) { static const auto m = [] { std::unordered_map<unsigned, const Glyph*> q; for (auto& g : GLYPHS) q[g.cp] = &g; return q; }(); auto i = m.find(c); return i == m.end() ? nullptr : i->second; }
  static int adv(unsigned c, int f) { if (c == ' ' || c == 0xA0) return 4*f; const Glyph* g = glyph(c); return (g ? g->w : 5)*f+f+(f+1)/2; }
  static int width(const std::string& s, int f) { int w = 0; for (size_t i = 0; i < s.size();) w += adv(::next(s, i), f); return w; }
  struct Line { SDL_Texture* t; int w, h; unsigned long used; }; std::map<std::string, Line> lines; unsigned long frame = 0;
  // y = top of the capitals, which are 7 f tall; line < 0 means no outline
  void text(const std::string& s, int x, int y, int f, unsigned c = 0xffffff, int line = 0x181226, int a = 255) {
    if (s.empty() || a <= 0) return; std::string key = std::to_string(f)+","+std::to_string(c)+","+std::to_string(line)+","+s; auto it = lines.find(key);
    if (it == lines.end()) { const int o = f, w = width(s, f)+2*o, h = 13*f+2*o; SDL_Surface* q = SDL_CreateRGBSurfaceWithFormat(0, w, h, 32, SDL_PIXELFORMAT_RGBA32); if (!q) return;
      auto shade = [&](int m) { return SDL_MapRGB(q->format, (c>>16&255)*m/100, (c>>8&255)*m/100, (c&255)*m/100); }; const bool lit = line >= 0 && ((c>>16&255)*3+(c>>8&255)*6+(c&255)) > 1100;
      for (int pass = line < 0 ? 1 : 0; pass < 2; pass++) { int X = o; const Uint32 dark = line < 0 ? 0 : SDL_MapRGB(q->format, line>>16&255, line>>8&255, line&255);
        for (size_t i = 0; i < s.size();) { unsigned cp = ::next(s, i); const Glyph* gl = glyph(cp);
          auto box = [&](int bx, int by, int bw, int bh) { if (pass) { R d{X+bx, o+by, bw, bh}; SDL_FillRect(q, &d, lit && by >= 7*f ? shade(80) : shade(100)); } else { R m{X+bx-o, o+by, bw+2*o, bh+f}, n{X+bx, o+by-o, bw, bh+2*o+f}; SDL_FillRect(q, &m, dark); SDL_FillRect(q, &n, dark); } };
          if (gl) for (int j = 0; j < 12; j++) for (int k = 0; k < 8; k++) { if (gl->rows[j]>>k&1) box(k*f, j*f, f+(f+1)/2, f); } else if (cp != ' ' && cp != 0xA0) { box(0, 3*f, 5*f, f); box(0, 9*f, 5*f, f); box(0, 3*f, f, 7*f); box(4*f, 3*f, f, 7*f); }
          X += adv(cp, f); } }
      SDL_Texture* t = SDL_CreateTextureFromSurface(r, q); SDL_FreeSurface(q); if (!t) return; SDL_SetTextureBlendMode(t, SDL_BLENDMODE_BLEND); it = lines.emplace(key, Line{t, w, h, 0}).first; }
    Line& l = it->second; l.used = frame; SDL_SetTextureAlphaMod(l.t, a); R d{x-f, y-4*f, l.w, l.h}; SDL_RenderCopy(r, l.t, nullptr, &d); }
  void center(const std::string& s, int x, int y, int f, unsigned c = 0xffffff, int line = 0x181226, int a = 255) { text(s, x-(width(s, f)-f)/2, y, f, c, line, a); }
  // forget text nobody has drawn for a while
  void sweep() { if (++frame%120) return; for (auto i = lines.begin(); i != lines.end();) if (frame-i->second.used > 240) { SDL_DestroyTexture(i->second.t); i = lines.erase(i); } else ++i; }
  static std::vector<std::string> wrap(const std::string& s, int max, int f) {
    std::vector<std::string> L{""}; for (size_t i = 0; i <= s.size();) { size_t e = s.find(' ', i); if (e == std::string::npos) e = s.size(); std::string w = s.substr(i, e-i); i = e+1;
      while (width(w, f) > max) { size_t n = 0, ok = 0; while (n < w.size()) { size_t m = n; ::next(w, m); if (width(w.substr(0, m), f) > max && ok) break; ok = n = m; } if (!L.back().empty()) L.push_back(""); L.back() = w.substr(0, ok); w = w.substr(ok); L.push_back(""); if (w.empty()) break; }
      std::string t = L.back().empty() ? w : L.back()+" "+w; if (width(t, f) > max) L.push_back(w); else L.back() = t; }
    L.erase(std::remove(L.begin(), L.end(), ""), L.end()); return L; }
};

// ---- sound: every effect is a few decaying tones or filtered noise ----
class Sound {
  struct V { int type; double f, f2, d, v, at, t = 0, ph = 0, lp = 0; }; std::vector<V> vs; SDL_AudioDeviceID dev = 0; double rate = 48000; unsigned seed = 1;
  static void cb(void* u, Uint8* b, int n) { auto& s = *static_cast<Sound*>(u); auto* o = reinterpret_cast<float*>(b); n /= 4; std::fill(o, o+n, 0.f);
    for (auto& v : s.vs) for (int i = 0; i < n && v.t < v.at+v.d; i++, v.t += 1/s.rate) { double t = v.t-v.at; if (t < 0) continue; double k = t/v.d, g = v.v*std::pow(.0001/v.v, k), x;
      if (v.type == 3) { s.seed = s.seed*1664525+1013904223; double w = (s.seed>>8)/8388608.-1; v.lp += (w-v.lp)*std::min(1., 6.283*v.f/s.rate); x = v.lp; } else { v.ph += v.f*std::pow(v.f2/v.f, k)/s.rate; double p = v.ph-std::floor(v.ph); x = v.type == 0 ? (p < .5 ? 1 : -1) : v.type == 1 ? 4*std::fabs(p-.5)-1 : 2*p-1; }
      o[i] += float(x*g); }
    if (s.song && !s.song->empty()) for (int i = 0; i < n; i++) { s.songV += (s.songTo-s.songV)*.0004; o[i] += (*s.song)[s.songAt]*float(s.songV); if (++s.songAt >= s.song->size()) s.songAt = 0; }
    s.vs.erase(std::remove_if(s.vs.begin(), s.vs.end(), [](const V& v) { return v.t >= v.at+v.d; }), s.vs.end()); }
  // music boxes: short loops, one step per eighth note. Digits and a-e are steps of the scale, '-' holds, '.' rests.
  struct Song { double bpm; int root; int scale[7]; int type; const char *lead, *bass; };
  std::vector<float> loops[8]; const std::vector<float>* song = nullptr; size_t songAt = 0; double songV = 0, songTo = 0; int songN = 0;
  static const Song& songOf(int n) { static const Song L[] = {
    {112, 60, {0,2,4,5,7,9,11}, 1, "4-7-9-7-8-7-5-4-3-5-7-5-4---2-4-5-7-9-b-a-9-7-5-4-3-2-1-0---....", "0---4---5---4---3---0---4---4---5---2---3---4---3---4---0---0---"},
    { 84, 57, {0,2,3,5,7,8,10}, 1, "7..9..b.c..b..9.a..9..7.8--.7--.5..7..9.b..9..7.8..6..4.7---....", "0-------5-------3-------4-------5-------3-------4-------0-------"},
    {126, 55, {0,2,3,5,7,9,10}, 0, "7.7a9.7.b.a9..7.5.5877..4.45..7.7.7a9.7.b.a9..c.b.9.8.6.7---7...", "0.4.6.4.0.4.6.4.3.7.9.7.0.4.6.4.0.4.6.4.0.4.6.4.4.8.3.7.0.4.0..."},
    {138, 62, {0,2,3,5,7,9,10}, 0, "7-879-7-5-4-2-4-5-567-5-4---2---7-879-7-b-a-9-7-8-6-7-4-7---7---", "0-4-0-4-6-3-6-3-3-7-3-7-4-8-4-8-0-4-0-4-5-9-5-9-6-3-4-8-0-4-0---"},
    { 72, 60, {0,2,4,5,7,9,11}, 1, "4---7-9-8-----5-3---5-7-6-------2---5-7-9---8-7-4---3-2-0-------", "0-------4-------3-------4-------1-------5-------3---4---0-------"},
    {150, 57, {0,2,3,5,7,8,10}, 0, "0-2-4-4-4-567-7-7-878-8-9-a99-7-5-467---7-878-8-9-a99-7-5-467---", "0---4---0---4---3---7---5---4---0---4---3---7---5---4---0---4---"}}; return L[n-1]; }
  void bake(int n) { auto& o = loops[n]; if (!o.empty()) return; const Song& q = songOf(n); const int step = int(rate*30/q.bpm), N = 64; o.assign(size_t(step)*N, 0);
    auto part = [&](const char* s, int down, int type, double v) { for (int i = 0; i < N; i++) { const char c = s[i]; if (c == '-' || c == '.') continue; int len = 1; while (i+len < N && s[i+len] == '-') len++; const int deg = c <= '9' ? c-'0' : c-'a'+10, note = q.root-down+q.scale[deg%7]+12*(deg/7); const double f = 440*std::pow(2, (note-69)/12.); const size_t a = size_t(i)*step, m = size_t(len)*step; for (size_t k = 0; k < m; k++) { const double t = k/rate, p = f*t-std::floor(f*t), e = std::min(1., t*180)*std::min(1., (m-k)/rate*60)*std::exp(-t*2.2); o[a+k] += float(v*e*(type ? 4*std::fabs(p-.5)-1 : p < .3 ? .55 : -.55)); } } };
    part(q.lead, 0, q.type, .5); part(q.bass, 24, 1, .6); }
  void tone(double f, double f2, double d, double v, int type = 0, double at = 0) { vs.push_back({type, f, f2, d, v, at}); } void hiss(double f, double d, double v) { vs.push_back({3, f, f, d, v, 0}); }
 public:
  bool mute = false;
  void open() { SDL_AudioSpec w{}, h{}; w.freq = 48000; w.format = AUDIO_F32SYS; w.channels = 1; w.samples = 512; w.callback = cb; w.userdata = this; dev = SDL_OpenAudioDevice(nullptr, 0, &w, &h, SDL_AUDIO_ALLOW_FREQUENCY_CHANGE); if (dev) { rate = h.freq; SDL_PauseAudioDevice(dev, 0); } }
  // song n (0 = none) that began `pos` seconds ago, at loudness v
  void music(int n, double pos, double v) { if (!dev) return; if (mute) v = 0; if (n && n != songN) bake(n); SDL_LockAudioDevice(dev); songTo = n ? v : 0; if (n) { auto& l = loops[n]; const size_t at = size_t(std::max(0., pos)*rate)%l.size(); const double off = std::fabs(double(at)-double(songAt)); if (n != songN || std::min(off, l.size()-off) > rate*.25) { song = &l; songAt = at; if (n != songN) songV = 0; songN = n; } } SDL_UnlockAudioDevice(dev); }
  void close() { if (dev) SDL_CloseAudioDevice(dev); dev = 0; }
  void play(const std::string& n, double k = 0) { if (mute || !dev) return; SDL_LockAudioDevice(dev); if (vs.size() < 40) {
    if (n == "jump") tone(230,430,.11,.035); else if (n == "land") hiss(500,.07,.12); else if (n == "swing") hiss(1800,.06,.05); else if (n == "hit") { hiss(1100,.07,.2); tone(150+k*90,80,.07,.1,1); } else if (n == "break") { hiss(2200,.17,.24); tone(210,60,.15,.12,1); }
    else if (n == "place") { tone(180,120,.07,.14,1); hiss(700,.05,.12); } else if (n == "splash") { hiss(1500,.22,.2); tone(420,160,.16,.05,1); } else if (n == "bite") { tone(880,1180,.07,.07); tone(1180,1480,.1,.07,0,.09); } else if (n == "plant") tone(300,520,.09,.08,1); else if (n == "pick") tone(620,920,.08,.045); else if (n == "burn") { hiss(3200,.25,.22); tone(300,110,.2,.05,2); } else if (n == "die") tone(420,70,.55,.08,2);
    else if (n == "buy") { int i = 0; for (double f : {523,659,784,1047}) tone(f,f,.13,.05,0,i++*.07); } else if (n == "star") tone(1900,2400,.07,.018,1); else if (n == "gem") { tone(988,988,.06,.04); tone(1319,1319,.12,.04,0,.06); } else if (n == "chat") tone(760,700,.05,.04,1);
    else if (n == "door") { tone(392,392,.08,.05,1); tone(523,523,.12,.05,1,.08); } else if (n == "no") tone(170,120,.13,.04); } SDL_UnlockAudioDevice(dev); }
};
