// Poses the game character for the app icon and writes 80x72 RGBA to stdout. Used by tools/make_icon.py
#include "../cpp/src/rig.hpp"
#include <cstdio>
#include <cstdlib>
int main(int n, char** a) { using namespace rig; static unsigned char b[80*72*4]; Pose p{}; static_cast<Frame&>(p) = anim("idle").f[0]; p.mouth = 0; p.wear.shirt = 2; p.wear.pants = 3; p.wear.feet = 8; p.wear.head = "cap"; auto g = [&](int i, double d) { return n > i ? atof(a[i]) : d; };
  p.r[ARM_L] = g(1, 62); p.r[FOREARM_L] = g(2, 12); p.r[ARM_R] = g(3, -45); p.r[FOREARM_R] = g(4, -50); auto m = render(p, b, 80, 72, 40.5, 60, false); fprintf(stderr, "%.1f %.1f\n", m[HAND_L].e+30, m[HAND_L].f+26); fwrite(b, 1, sizeof b, stdout); }
