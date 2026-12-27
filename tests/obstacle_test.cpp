// Build/run: g++ -std=c++17 -O2 -o /tmp/obstacle_test tests/obstacle_test.cpp && /tmp/obstacle_test
#include <stdio.h>
#include <vector>
#include <math.h>
#include "../Flight.h"
using namespace fl;
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { ++fails; printf("FAIL: "); printf(__VA_ARGS__); printf("\n"); } } while (0)
int main() {
  // one building: 20 m x 10 m, rotated 30 degrees, centre (100, 50), roof 15 m, on flat ground at 0 m
  static const float rot = 30 * 3.14159265f / 180;
  static const obs::Box box = {100, 50, 10, 5, cosf(rot), sinf(rot), 15};
  static const uint16_t items[1] = {0};
  static std::vector<uint16_t> start;
  const int N = 47; start.assign(N * N + 1, 0);
  for (int gy = 0; gy < N; ++gy) for (int gx = 0; gx < N; ++gx) { float cx = -700 + gx * 30.0f, cy = -700 + gy * 30.0f; bool near = fabsf(cx + 15 - 100) < 30 && fabsf(cy + 15 - 50) < 30; start[gy * N + gx + 1] = start[gy * N + gx] + (near ? 1 : 0); }
  // items list must follow the cell order: rebuild properly
  std::vector<uint16_t> it; std::vector<uint16_t> st(N * N + 1, 0);
  for (int gy = 0; gy < N; ++gy) for (int gx = 0; gx < N; ++gx) { float cx = -700 + gx * 30.0f, cy = -700 + gy * 30.0f; bool near = fabsf(cx + 15 - 100) < 30 && fabsf(cy + 15 - 50) < 30; st[gy * N + gx] = it.size(); if (near) it.push_back(0); }
  st[N * N] = it.size();
  obs::Set &S = obs::set(); S.b = &box; S.n = 1; S.cells = N; S.cell = 30; S.half = 700; S.cellStart = st.data(); S.cellItems = it.data();
  auto g0 = [](float, float) { return fl::terrainH(100, 50); };   // flat enough around the box for these checks
  // 1. points: inside, near a corner, beside, above the roof
  CHECK(obs::touches(100, 50, 5, 0.3f, g0), "centre of the building should be solid");
  CHECK(!obs::touches(100, 50, 20, 0.3f, g0), "above the roof is free");
  CHECK(!obs::touches(100 + 30, 50, 5, 0.3f, g0), "30 m away is free");
  // the long axis runs at 30 degrees: a point 9.5 m along it is inside, 10.6 m is outside
  float ux = cosf(rot), uy = sinf(rot);
  CHECK(obs::touches(100 + ux * 9.5f, 50 + uy * 9.5f, 5, 0.1f, g0), "9.5 m along the long axis is inside");
  CHECK(!obs::touches(100 + ux * 10.6f, 50 + uy * 10.6f, 5, 0.1f, g0), "10.6 m along the long axis is outside");
  // short axis half size 5: 5.2 m across is outside for a point, inside for a 0.32 m sphere
  float vx = -sinf(rot), vy = cosf(rot);
  CHECK(!obs::touches(100 + vx * 5.2f, 50 + vy * 5.2f, 5, 0.05f, g0), "5.2 m across is outside for a point");
  CHECK(obs::touches(100 + vx * 5.2f, 50 + vy * 5.2f, 5, 0.32f, g0), "5.2 m across touches a 0.32 m sphere");
  // 2. the drone: hit the wall HARD (8 m/s, above crashSpeed): must crash. Fly over the roof: must not.
  const float G0 = fl::terrainH(100, 50);   // the roof line is measured from the ground under the building centre (terrainH, not 0)
  DroneParams P; Drone d; droneReset(d); { float ux0 = cosf(rot), uy0 = sinf(rot); d.pos = {100 - ux0 * 13, 50 - uy0 * 13, G0 + 6}; d.vel = {8 * ux0, 8 * uy0, 0}; } d.airborne = true; d.airborne = true;
  Command c; c.throttle = P.hoverThrottle() * 1.0f; c.pitch = 0.0f;
  bool crashed = false; float t = 0; for (; t < 3 && !crashed; t += 0.002f) { droneStep(d, c, P, 0.002f); crashed = d.crashed; }
  CHECK(crashed, "hitting a wall at 8 m/s must crash (x=%.1f z=%.1f t=%.2f)", d.pos.x, d.pos.z, t);
  CHECK(d.pos.x < 100, "crash happened before reaching the building centre (x=%.1f)", d.pos.x);
  droneReset(d); d.pos = {40, 50, G0 + 40}; d.airborne = true; c.pitch = 0.5f; c.throttle = P.hoverThrottle(); crashed = false;
  for (t = 0; t < 12 && d.pos.x < 180; t += 0.002f) { droneStep(d, c, P, 0.002f); if (d.pos.z < G0 + 25) c.throttle = P.hoverThrottle() * 1.05f; else c.throttle = P.hoverThrottle() * 0.98f; if (d.crashed) break; }
  CHECK(!d.crashed, "flying over the roof must not crash (x=%.1f z=%.1f)", d.pos.x, d.pos.z);
  // 4. roof = ground. Drop onto the 15 m roof slowly and level: it must park there (not crash) and stay put. Drop fast: crash.
  droneReset(d); d.pos = {100, 50, G0 + 17}; d.airborne = true; c = Command(); c.throttle = P.hoverThrottle() * 0.9f;
  for (t = 0; t < 8; t += 0.002f) droneStep(d, c, P, 0.002f);
  CHECK(!d.crashed, "a gentle descent onto the roof must not crash (z=%.2f vz=%.2f)", d.pos.z, d.vel.z);
  CHECK(fabsf(d.pos.z - (G0 + 15 + 0.32f)) < 0.05f && fabsf(d.vel.z) < 0.05f, "parked on the roof (z=%.3f vz=%.3f)", d.pos.z, d.vel.z);
  droneReset(d); d.pos = {100, 50, G0 + 60}; d.airborne = true; c.throttle = 0.0f; crashed = false;
  for (t = 0; t < 6 && !crashed; t += 0.002f) { droneStep(d, c, P, 0.002f); crashed = d.crashed; }
  CHECK(crashed, "free-falling onto the roof must crash");
  // 5. wall = ground too: brush it slowly and slide along it, no crash; the sphere is never inside the box afterwards
  droneReset(d); { float ux0 = cosf(rot), uy0 = sinf(rot); d.pos = {100 - ux0 * 20, 50 - uy0 * 20, G0 + 8}; } d.airborne = true; c = Command(); c.throttle = P.hoverThrottle(); c.pitch = 0.12f; c.pitch = 0.12f;   // gentle lean toward +x, the building
  bool inside = false; for (t = 0; t < 12; t += 0.002f) { droneStep(d, c, P, 0.002f); if (d.crashed) break; float nx, ny, nz, dep; if (obs::contact(d.pos.x, d.pos.y, d.pos.z, 0.05f, g0, nx, ny, nz, dep) && dep > 0.1f) inside = true; if (d.pos.z < G0 + 5) c.throttle = P.hoverThrottle() * 1.1f; else c.throttle = P.hoverThrottle(); }
  CHECK(!d.crashed, "touching the wall slowly must not crash (x=%.2f z=%.2f)", d.pos.x, d.pos.z);
  CHECK(!inside, "the drone must never sink more than 0.1 m into the building");
  // 3. no obstacle set: nothing changes
  S.b = nullptr; droneReset(d); d.pos = {100, 50, 5}; d.airborne = true; droneStep(d, c, P, 0.002f); CHECK(!d.crashed, "no obstacles: no crash");
  // 6. outside the pack the ground fades to zero over `fade` metres (no wall made of the repeated edge row)
  { static const int16_t hh[4] = {100, 100, 100, 100}; fl::RealGrid &g = fl::realGrid(); const int16_t *h0 = g.h; int n0 = g.n; float ha = g.half, fa = g.fade, ia = g.inv;
    g.h = hh; g.n = 2; g.half = 10; g.inv = 1; g.fade = 200;
    CHECK(fabsf(fl::realHeight(5, 5) - 100) < 0.01f, "inside the pack the height is unchanged (%.2f)", fl::realHeight(5, 5));
    CHECK(fabsf(fl::realHeight(110, 0) - 50) < 0.6f, "100 m outside the pack: half the height (%.1f)", fl::realHeight(110, 0));
    CHECK(fl::realHeight(400, 0) == 0, "300 m outside the pack: zero");
    g.h = h0; g.n = n0; g.half = ha; g.fade = fa; g.inv = ia; }
  printf(fails ? "FAILED %d\n" : "ALL OK\n", fails); return fails != 0;
}
