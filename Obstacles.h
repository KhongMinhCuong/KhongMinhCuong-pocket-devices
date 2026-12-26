#pragma once
// Buildings as solid boxes for the flight physics (pure C++, tested on a PC in tests/obstacle_test.cpp).
// A building is an oriented rectangle (centre, half sizes, rotation) with a roof height ABOVE THE GROUND at its centre.
// The web page draws the same buildings from the same pack, so what you see is what you hit. Trees are not obstacles (by design).
#include <stdint.h>
#include <math.h>
namespace obs {
struct Box { float x, y, hw, hd, c, s, top; };            // top is a height above the local ground, in metres
struct Set { const Box *b = nullptr; int n = 0; const uint16_t *cellStart = nullptr; const uint16_t *cellItems = nullptr; int cells = 0; float cell = 30, half = 700; };
inline Set &set() { static Set s; return s; }
// inside test: a sphere of radius r around p against a box
inline bool hit(const Box &o, float px, float py, float pz, float groundZ, float r) {
  float dx = px - o.x, dy = py - o.y, u = dx * o.c + dy * o.s, v = -dx * o.s + dy * o.c;
  float qx = fabsf(u) - o.hw, qy = fabsf(v) - o.hd; float ex = qx > 0 ? qx : 0, ey = qy > 0 ? qy : 0;
  if (ex * ex + ey * ey >= r * r) return false;           // outside in plan, with the sphere radius
  return pz - r < groundZ + o.top;                         // below the roof line (a drone higher than the roof flies over)
}
// Returns true when (px,py,pz) touches a building; groundOf gives the ground height at a point (the box stands on the ground at its centre)
template <class G> inline bool touches(float px, float py, float pz, float r, G groundOf) {
  const Set &S = set(); if (!S.b || !S.cellStart) return false;
  int gx = (int)((px + S.half) / S.cell), gy = (int)((py + S.half) / S.cell); if (gx < 0 || gy < 0 || gx >= S.cells || gy >= S.cells) return false;
  int c = gy * S.cells + gx;
  for (int k = S.cellStart[c]; k < S.cellStart[c + 1]; ++k) { const Box &o = S.b[S.cellItems[k]]; if (hit(o, px, py, pz, groundOf(o.x, o.y), r)) return true; }
  return false;
}
}  // namespace obs
