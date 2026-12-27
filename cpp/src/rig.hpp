// Skeleton, poses and the RotSprite-style pixel renderer.
#pragma once
#include "gear_data.hpp"
#include <algorithm>
#include <cmath>
#include <map>
#include <string>
#include <vector>

namespace rig {
using namespace rigdata;
enum { ROOT, PELVIS, TORSO, HEAD, EAR, ARM_L, FOREARM_L, HAND_L, ARM_R, FOREARM_R, HAND_R, THIGH_L, SHIN_L, FOOT_L, THIGH_R, SHIN_R, FOOT_R, NB };
struct M { double a, b, c, d, e, f; };
inline M mul(const M& m, const M& n) { return {m.a*n.a+m.c*n.b, m.b*n.a+m.d*n.b, m.a*n.c+m.c*n.d, m.b*n.c+m.d*n.d, m.a*n.e+m.c*n.f+m.e, m.b*n.e+m.d*n.f+m.f}; }
inline M inv(const M& m) { double d = m.a*m.d-m.b*m.c; return {m.d/d, -m.b/d, -m.c/d, m.a/d, (m.c*m.f-m.d*m.e)/d, (m.b*m.e-m.a*m.f)/d}; }
struct Wear { const char *hand = nullptr, *hair = nullptr, *head = nullptr, *face = nullptr, *back = nullptr, *chest = nullptr, *wingFar = nullptr, *wingNear = nullptr; int shirt = 0, pants = 0, feet = 0; };   // colours: 0-4 are rows of PAL, 5+ are DYEs
struct Pose : Frame { Wear wear; double flap = 0; void clear(int b) { r[b] = x[b] = y[b] = 0; } void copy(int b, const Frame& o, int from) { r[b] = o.r[from]; x[b] = o.x[from]; y[b] = o.y[from]; } };
inline const Anim& anim(const std::string& n) { for (auto& a : ANIMS) if (n == a.name) return a; return ANIMS[0]; }

struct Image { const Part* p; int W, H; std::vector<unsigned char> px; const unsigned char (*pal)[3] = nullptr; };
// EPX three times over, so that rotated pixels keep clean edges
inline const std::map<std::string, Image>& images() {
  static const auto all = [] { std::map<std::string, Image> r;
    auto add = [&r](const Part& p, const unsigned char (*pal)[3]) { std::vector<unsigned char> b(p.w*p.h); for (size_t i = 0; i < b.size(); i++) b[i] = p.px_[i] == '.' ? 0 : p.px_[i]-96; int W = p.w, H = p.h;
      for (int n = 0; n < 3; n++) { std::vector<unsigned char> o(W*H*4); auto at = [&](int x, int y) { return x<0||y<0||x>=W||y>=H ? 0 : b[y*W+x]; };
        for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { int P = at(x,y), A = at(x,y-1), R = at(x+1,y), C = at(x-1,y), D = at(x,y+1), i = y*2*W*2+x*2;
          o[i] = C==A&&C!=D&&A!=R ? A : P; o[i+1] = A==R&&A!=C&&R!=D ? R : P; o[i+W*2] = D==C&&D!=R&&C!=A ? C : P; o[i+W*2+1] = R==D&&R!=A&&D!=C ? D : P; }
        b.swap(o); W *= 2; H *= 2; }
      r[p.name] = {&p, W, H, std::move(b), pal}; };
    for (auto& p : PARTS) add(p, nullptr); for (auto& e : EXTRAS) add(e.part, e.pal);
    return r; }(); return all; }

// a dye repaints what the red, jeans and boot rows repaint, keeping their light and dark order
inline const unsigned char (*palette(int tint))[3] {
  if (tint < 5) return PAL[tint];
  static const auto all = [] { constexpr int N = int(std::size(DYE)); std::vector<std::vector<unsigned char>> v(N); const int like[] = {1, 1, 3, 4};
    for (int d = 0; d < N; d++) { const int L = like[d < 4 ? d : (d == 11 || d == 12 || d == 13 ? 3 : 1)]; for (int c = 0; c < 17; c++) { const unsigned char *a = PAL[L][c], *b = PAL[0][c]; const bool dyed = a[0] != b[0] || a[1] != b[1] || a[2] != b[2]; const unsigned char* q = dyed ? DYE[d][c < 5 ? c : c == 7 ? 2 : 3] : b; v[d].insert(v[d].end(), q, q+3); } }
    return v; }(); return reinterpret_cast<const unsigned char (*)[3]>(all[std::min(tint-5, int(std::size(DYE))-1)].data()); }

inline std::vector<M> world(const Pose& p) { std::vector<M> w(NB); for (int i = 0; i < NB; i++) { auto& b = BONES[i]; double a = p.r[i]*M_PI/180, c = std::cos(a), s = std::sin(a), px = b.parent < 0 ? 0 : BONES[b.parent].x, py = b.parent < 0 ? 0 : BONES[b.parent].y; M l{c, s, -s, c, b.x-px+p.x[i], b.y-py+p.y[i]}; w[i] = b.parent < 0 ? l : mul(w[b.parent], l); } return w; }

// draws into RGBA; ox, oy = where the ground point between the feet lands
inline std::vector<M> render(const Pose& pose, unsigned char* buf, int w, int h, double ox, double oy, bool flip) {
  static const char* EY[] = {"eyes_open","eyes_closed","eyes_hurt"}; static const char* MO[] = {"mouth_neutral","mouth_open","mouth_smile"};
  const auto mats = world(pose); const Wear& q = pose.wear;
  auto put = [&](const char* name, int tint = 0) {
    if (!name) return; const Image& im = images().at(name); const Part& p = *im.p; const Bone& b = BONES[p.bone]; const auto* col = im.pal ? im.pal : palette(tint);
    M m = mul({1,0,0,1,ox-BONES[0].x,oy-BONES[0].y}, mul(mats[p.bone], {1,0,0,1,-b.x,-b.y}));
    if (p.piv && pose.flap) { double a = pose.flap*p.dir*M_PI/180, c = std::cos(a), s = std::sin(a); m = mul(m, mul({c,s,-s,c,p.px,p.py}, {1,0,0,1,-p.px,-p.py})); }
    const M iv = inv(m); double X0 = 1e9, X1 = -1e9, Y0 = 1e9, Y1 = -1e9;
    for (int k = 0; k < 4; k++) { double cx = p.x+(k&1)*p.w, cy = p.y+(k>>1)*p.h, X = m.a*cx+m.c*cy+m.e, Y = m.b*cx+m.d*cy+m.f; X0 = std::min(X0, X); X1 = std::max(X1, X); Y0 = std::min(Y0, Y); Y1 = std::max(Y1, Y); }
    for (int y = std::max(0, int(std::floor(Y0))); y < std::min(h, int(std::ceil(Y1))); y++) for (int x = std::max(0, int(std::floor(X0))); x < std::min(w, int(std::ceil(X1))); x++) {
      double sx = iv.a*(x+.5)+iv.c*(y+.5)+iv.e, sy = iv.b*(x+.5)+iv.d*(y+.5)+iv.f; int u = int(std::floor((sx-p.x)*8+1e-6)), v = int(std::floor((sy-p.y)*8+1e-6)); if (u<0||v<0||u>=im.W||v>=im.H) continue;
      int c = im.px[v*im.W+u]; if (!c) continue; unsigned char* d = buf+(y*w+(flip ? w-1-x : x))*4; const auto* k = col[c-1]; d[0] = k[0]; d[1] = k[1]; d[2] = k[2]; d[3] = 255; } };
  put(q.wingFar); put(q.wingNear);
  put(q.back); put(q.hand); put("hand_l"); put("forearm_l"); put("arm_l", q.shirt); put("shin_l", q.pants); put("foot_l", q.feet); put("thigh_l", q.pants); put("shin_r", q.pants); put("foot_r", q.feet); put("thigh_r", q.pants);
  put("torso", q.shirt); put(q.chest); put("pelvis", q.pants); put("ear"); put("head"); put(MO[pose.mouth]); put(EY[pose.eyes]); put(q.hair); put(q.face); put(q.head); put("forearm_r"); put("arm_r", q.shirt); put("hand_r");
  return mats;
}
}
