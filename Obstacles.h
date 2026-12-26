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
// Contact of a sphere with the buildings, treated like the ground: a building is a solid column from the ground up to its roof line.
// Fills the push-out normal and the penetration depth of the deepest contact. Roof = normal up, wall = normal horizontal.
template <class G> inline bool contact(float px, float py, float pz, float r, G groundOf, float &nx, float &ny, float &nz, float &depth) {
  const Set &S = set(); if (!S.b || !S.cellStart) return false;
  int gx = (int)((px + S.half) / S.cell), gy = (int)((py + S.half) / S.cell); if (gx < 0 || gy < 0 || gx >= S.cells || gy >= S.cells) return false;
  int c = gy * S.cells + gx; bool found = false; depth = 0;
  for (int k = S.cellStart[c]; k < S.cellStart[c + 1]; ++k) {
    const Box &o = S.b[S.cellItems[k]]; float top = groundOf(o.x, o.y) + o.top;
    float dx = px - o.x, dy = py - o.y, u = dx * o.c + dy * o.s, v = -dx * o.s + dy * o.c;
    float cu = u < -o.hw ? -o.hw : (u > o.hw ? o.hw : u), cv = v < -o.hd ? -o.hd : (v > o.hd ? o.hd : v);
    float du = u - cu, dv = v - cv, dz = pz > top ? pz - top : 0.0f, d2 = du * du + dv * dv + dz * dz, lu, lv, lz;   // lu,lv: local push direction
    if (d2 > 1e-10f) { if (d2 >= r * r) continue; float d = sqrtf(d2); lu = du / d; lv = dv / d; lz = dz / d; if (r - d <= depth) continue; depth = r - d; }
    else {   // the centre is inside the column: leave by the nearest face
      float eu = o.hw - fabsf(u), ev = o.hd - fabsf(v), ez = top - pz; lu = lv = lz = 0;
      if (ez <= eu && ez <= ev) lz = 1; else if (eu <= ev) lu = u < 0 ? -1.0f : 1.0f; else lv = v < 0 ? -1.0f : 1.0f;
      float e = lz > 0 ? ez : (lu != 0 ? eu : ev); if (e + r <= depth) continue; depth = e + r;
    }
    nx = lu * o.c - lv * o.s; ny = lu * o.s + lv * o.c; nz = lz; found = true;
  }
  return found;
}
}  // namespace obs
