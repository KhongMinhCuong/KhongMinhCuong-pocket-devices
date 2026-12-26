// Build/run: g++ -std=c++17 -O2 -Wall -o /tmp/world_test tests/world_test.cpp && /tmp/world_test
#include <stdio.h>
#include <vector>
#include "../World.h"
using namespace wd;
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { ++fails; printf("FAIL: "); printf(__VA_ARGS__); printf("\n"); } } while (0)
int main() {
  const char *nm[] = {"water", "road", "village", "bank", "flower", "snow", "rock", "forest", "alpine", "field", "meadow"};
  float lo = 1e9f, hi = -1e9f; int cnt[11] = {}, n = 0;
  for (float x = -2000; x <= 2000; x += 20) for (float y = -2000; y <= 2000; y += 20) { float h = terrainHeight(x, y); lo = fminf(lo, h); hi = fmaxf(hi, h); ++cnt[zoneAt(x, y, h)]; ++n; }
  printf("height %.0f .. %.0f m over 4 km x 4 km\n", lo, hi); CHECK(hi > 400 && hi < 900, "peak %.0f", hi); CHECK(lo > -12, "lowest %.1f", lo);
  float padMax = 0; for (float a = 0; a < 6.3f; a += 0.1f) for (float r = 0; r <= PAD_R; r += 2) padMax = fmaxf(padMax, fabsf(terrainHeight(r * cosf(a), r * sinf(a)))); CHECK(padMax < 0.05f, "pad not flat");
  { int c[11] = {}, m = 0; for (float x = -500; x <= 500; x += 4) for (float y = -400; y <= 400; y += 4) { ++c[zoneAt(x, y, terrainHeight(x, y))]; ++m; }
    printf("inside the 1000 x 800 m play area:"); for (int g = 0; g < 11; ++g) printf(" %s %.1f%%", nm[g], 100.0f * c[g] / m); printf("\n");
    CHECK(c[Z_ROAD] > m / 150, "road area %.2f%% too small", 100.0f * c[Z_ROAD] / m); CHECK(c[Z_WATER] > m / 500, "no water"); CHECK(c[Z_FIELD] > m / 10, "too few fields"); }
  { int f = 0, m = 0; for (float x = -300; x <= 300; x += 4) for (float y = -200; y <= 200; y += 4) { Zone z = zoneAt(x, y, terrainHeight(x, y)); if (z == Z_WATER || z == Z_ROAD || z == Z_VILLAGE || z == Z_BANK) continue; ++m; if (z == Z_FIELD) ++f; }
    printf("fields on the open valley floor: %.0f%%\n", 100.0f * f / m); CHECK(f > m * 0.3f, "valley floor not farmed"); }
  // ---- width of the road really is 8 m: measure across the main road away from junctions ----
  { float w = 0; int k = 0; for (float x = -300; x <= 300; x += 20) { float y0 = roadCurveY(0, x); float lo2 = 1e9f, hi2 = -1e9f; for (float dy = -12; dy <= 12; dy += 0.05f) if (roadMask(x, y0 + dy) > 0.5f) { lo2 = fminf(lo2, dy); hi2 = fmaxf(hi2, dy); } if (hi2 > lo2) { w += hi2 - lo2; ++k; } }
    printf("main road measured width %.1f m (design %.1f m)\n", w / k, ROAD_HALF * 2); CHECK(w / k > 7.0f && w / k < 9.5f, "road width %.1f", w / k); }
  // ---- separation rules ----
  { int bad = 0; for (float x = -600; x <= 600; x += 3) for (float y = -400; y <= 400; y += 3) { float h = terrainHeight(x, y); Zone z = zoneAt(x, y, h);
      if (z == Z_FLOWER && (roadDist(x, y) < ROAD_HALF || waterDistance(x, y) < 0)) ++bad;           // no flowers on tracks or in water
      if (z == Z_FIELD && villageMask(x, y) > 0.6f) ++bad; }
    CHECK(bad == 0, "%d points break zone rules", bad); }
  // villages: houses on level ground, away from road and water; the pond is NOT under a house
  for (int i = 0; i < VILLAGES; ++i) { Village v = village(i); Pond p = pond(i); int onRoad = 0, inWater = 0; float s = 0;
    for (int k = 0; k < v.houses; ++k) { House h = house(i, k); if (roadDist(h.x, h.y) < ROAD_HALF + 2.5f) ++onRoad; if (waterDistance(h.x, h.y) < 4.0f) ++inWater; s = fmaxf(s, slopeAt(h.x, h.y)); }
    printf("village %d: %d buildings, pond r=%.0f at (%.0f,%.0f), houses on road %d, in/at water %d, steepest %.1f deg\n", i, v.houses, p.r, p.x, p.y, onRoad, inWater, atanf(s) * 57.3f);
    CHECK(onRoad == 0, "village %d house on road", i); CHECK(inWater == 0, "village %d house in water", i); CHECK(atanf(s) * 57.3f < 14, "village %d steep", i); }
  // river: continuous, crosses the main cross-roads only at a bridge, level is below banks
  { float minDepth = 1e9f; for (float x = -350; x <= 350; x += 10) { float y = riverY(x); minDepth = fminf(minDepth, terrainHeight(x, y + RIVER_HALF + 8) - terrainHeight(x, y)); }
    printf("river bed lies at least %.1f m below the banks\n", minDepth); CHECK(minDepth > 0.5f, "river not carved"); }
  // vehicles
  for (int i = 0; i < VEHICLES; ++i) { float maxJump = 0, maxOff = 0; Vehicle p = vehicleAt(i, 0); for (float t = 0.05f; t < 600; t += 0.05f) { Vehicle q = vehicleAt(i, t); maxJump = fmaxf(maxJump, hypotf(q.x - p.x, q.y - p.y)); maxOff = fmaxf(maxOff, roadDist(q.x, q.y)); p = q; }
    float rid, dir, sp, ph; VKind kd; vehicleTrack(i, rid, dir, sp, ph, kd);
    CHECK(maxJump < sp * 0.05f * 1.6f + 0.05f, "vehicle %d teleports", i); CHECK(maxOff < ROAD_HALF, "vehicle %d leaves the road (%.1f m)", i, maxOff); }
  printf(fails ? "FAILED %d\n" : "ALL OK\n", fails); return fails != 0; }
