#pragma once
// Rustic countryside world. Pure C++ (no Arduino deps), tested on a PC (tests/world_test.cpp) and mirrored in the browser (GamePage.h).
// Everything is a deterministic function of (x, y): no tables, no stored map. Units are metres, world x east, y north.
//   - mountain ranges (up to ~ 520 m, real-world proportions), foothills, a valley floor with fields, dirt roads, villages, flower hills.
#include <math.h>
#include <stdint.h>
namespace wd {
inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
inline float sstep(float a, float b, float x) { float t = clampf((x - a) / (b - a), 0, 1); return t * t * (3 - 2 * t); }
inline float hash2(int x, int y, uint32_t seed = 7) { uint32_t h = (uint32_t)x * 374761393u + (uint32_t)y * 668265263u + seed * 2246822519u; h = (h ^ (h >> 13)) * 1274126177u; return ((h ^ (h >> 16)) & 0xFFFFFF) / 16777215.0f; }
inline float vnoise(float x, float y, uint32_t seed = 7) {          // smooth value noise, range 0..1
  int xi = (int)floorf(x), yi = (int)floorf(y); float fx = x - xi, fy = y - yi, u = fx * fx * (3 - 2 * fx), v = fy * fy * (3 - 2 * fy);
  float a = hash2(xi, yi, seed), b = hash2(xi + 1, yi, seed), c = hash2(xi, yi + 1, seed), d = hash2(xi + 1, yi + 1, seed);
  return a + (b - a) * u + (c - a) * v + (a - b - c + d) * u * v;
}
inline float fbm(float x, float y, int oct, uint32_t seed = 7) { float s = 0, a = 0.5f, f = 1; for (int i = 0; i < oct; ++i) { s += a * vnoise(x * f, y * f, seed + i * 13); a *= 0.5f; f *= 2.03f; } return s; }
// ridged noise: sharp crests, the shape of real mountain ranges
inline float ridged(float x, float y, int oct, uint32_t seed) { float s = 0, a = 0.5f, f = 1, w = 1; for (int i = 0; i < oct; ++i) { float n = 1 - fabsf(2 * vnoise(x * f, y * f, seed + i * 17) - 1); n *= n; n *= w; w = clampf(n * 1.6f, 0, 1); s += n * a; a *= 0.5f; f *= 2.1f; } return s; }

// ---- Layout (all positions are fixed constants, so board and browser agree) ----
constexpr float PAD_R = 22.0f;                       // flat landing area at the origin
constexpr float VALLEY_HALF = 260.0f;                 // small world: the farmed valley is about 520 m wide
constexpr float VALLEY_END_X = 200.0f;                 // flat ground reaches |x| = 200 + 0.9*VALLEY_HALF; beyond that the valley is closed by mountains
constexpr float ROAD_LIMIT = 210.0f;                  // roads exist only on the valley floor: nothing beyond this distance from the valley axis                // half width of the farmed valley, in metres
// The valley runs roughly east-west and meanders. Distance from its centre line:
inline float valleyCentreY(float x) { return 60.0f * sinf(x * 0.0021f + 0.6f) + 25.0f * sinf(x * 0.0057f + 2.1f); }
inline float valleyDist(float x, float y) { float e = fmaxf(0.0f, fabsf(x) - VALLEY_END_X), s = y - valleyCentreY(x); return sqrtf(s * s + e * e); }   // distance from the valley floor: also grows past the ends, so mountains close it

inline float baseHeight(float x, float y) {
  float vd = valleyDist(x, y);
  float wall = sstep(VALLEY_HALF * 0.9f, VALLEY_HALF * 3.1f, vd);               // 0 on the valley floor, 1 high in the mountains
  float rolling = 6.0f * (fbm(x * 0.006f, y * 0.006f, 3, 11) - 0.5f) + 2.0f * (fbm(x * 0.03f, y * 0.03f, 2, 31) - 0.5f);
  float foothill = sstep(VALLEY_HALF * 0.5f, VALLEY_HALF * 1.2f, vd) * 70.0f * fbm(x * 0.004f, y * 0.004f, 3, 21);
  float range = ridged(x * 0.0021f + 3.0f, y * 0.0021f - 5.0f, 5, 41);          // 0..~1
  float peaks = wall * wall * (90.0f + 640.0f * range);                          // tops out around 700 m: tall Alpine-scale ranges
  float valleyBed = 4.0f * (fbm(x * 0.002f, y * 0.002f, 2, 51) - 0.5f) + 0.0004f * (valleyCentreY(x) - y) * 0 ;
  return valleyBed + rolling * (1 - wall * 0.6f) + foothill + peaks;
}
// ---- Roads: dirt tracks as polylines of cubic-sine curves; each returns its distance to the centre line ----
inline float roadCurveY(int id, float x) {
  switch (id) {
    case 0: return valleyCentreY(x) * 0.5f - 18.0f + 14.0f * sinf(x * 0.011f);                           // main road along the valley
    case 1: return 0;                                                                                   // (cross roads use x as the parameter, see crossRoadX)
    default: return 0;
  }
}
inline float crossRoadX(int id, float y) {        // two roads that cross the valley from side to side
  return id == 0 ? 150.0f + 14.0f * sinf(y * 0.017f + 1.0f) : -140.0f + 16.0f * sinf(y * 0.014f + 2.4f);
}
inline float roadDist(float x, float y, int *which = nullptr) {
  float d0 = fabsf(y - roadCurveY(0, x)) * 0.97f;                                    // slope correction is minor, curves are gentle
  float d1 = fabsf(x - crossRoadX(0, y)) * 0.97f, d2 = fabsf(x - crossRoadX(1, y)) * 0.97f;
  float d = d0; int w = 0; if (d1 < d) { d = d1; w = 1; } if (d2 < d) { d = d2; w = 2; }
  // roads only exist on the valley floor and low slopes
  if (which) *which = w;
  if (valleyDist(x, y) > ROAD_LIMIT) d = 1e6f;
  return d;
}
constexpr float ROAD_HALF = 4.0f;                    // dirt roads are 8 m wide: about three cars side by side
// The track fades out before the landing pad so the pad stays perfectly level.
inline float roadMask(float x, float y) { return (1 - sstep(ROAD_HALF * 0.7f, ROAD_HALF * 1.25f, roadDist(x, y))) * sstep(PAD_R * 1.2f, PAD_R * 2.2f, sqrtf(x * x + y * y)); }

// ---- Water: one river along the valley (north of the main road) and a pond beside each village ----
constexpr float RIVER_HALF = 5.0f, RIVER_DEPTH = 1.8f;
inline float riverY(float x) { return valleyCentreY(x) + 125.0f + 12.0f * sinf(x * 0.0085f + 1.0f) + 6.0f * sinf(x * 0.021f); }
inline float riverDist(float x, float y) { return fabsf(y - riverY(x)) * 0.99f; }

// ---- Villages: fixed centres on the valley floor, laid out around the roads ----
struct Village { float x, y; int houses; };
constexpr int VILLAGES = 3;
inline Village village(int i) {
  static const float xs[VILLAGES] = {150.0f, -140.0f, 320.0f};
  float x = xs[i], y = i == 2 ? roadCurveY(0, x) + 40.0f : (i == 0 ? roadCurveY(0, x) + 6.0f : roadCurveY(0, x) - 6.0f);
  return {x, y, i == 0 ? 11 : (i == 1 ? 8 : 6)};
}
struct Pond { float x, y, r; };
constexpr int PONDS = VILLAGES;
inline Pond pond(int i) {
  static const float ox[VILLAGES] = {-75.0f, 70.0f, 65.0f}, oy[VILLAGES] = {-60.0f, -65.0f, 60.0f}, rr[VILLAGES] = {24.0f, 20.0f, 18.0f};
  Village v = village(i); return {v.x + ox[i], v.y + oy[i], rr[i]};
}
inline float nearestVillageDist(float x, float y) { float m = 1e9f; for (int i = 0; i < VILLAGES; ++i) { Village v = village(i); m = fminf(m, sqrtf((x - v.x) * (x - v.x) + (y - v.y) * (y - v.y))); } return m; }
struct House { float x, y, w, d, wall, roof, rot; int kind; };   // kind 0 house, 1 barn, 2 shed
inline House house(int vi, int k) {
  Village v = village(vi);
  float a = hash2(vi * 31 + k, 5, 91) * 6.2832f, r = 14.0f + 10.0f * sqrtf((float)k + 0.5f) + 8.0f * hash2(vi, k, 17);
  House h; h.x = v.x + cosf(a) * r; h.y = v.y + sinf(a) * r * 0.7f;
  // keep clear of the road: push houses off the carriageway
  for (int it = 0; it < 4; ++it) { int wh = 0; float rd = roadDist(h.x, h.y, &wh); if (rd >= 10.0f) break; float push = 10.5f - rd;
    if (wh == 0) h.y += (h.y >= roadCurveY(0, h.x) ? 1 : -1) * push; else h.x += (h.x >= crossRoadX(wh - 1, h.y) ? 1 : -1) * push; }
  for (int p = 0; p < PONDS; ++p) { Pond pd = pond(p); float dx = h.x - pd.x, dy = h.y - pd.y, dd = sqrtf(dx * dx + dy * dy), lim = pd.r + 12.0f;   // keep off the water and its bank
    if (dd < lim) { if (dd < 1e-3f) { dx = 1; dy = 0; dd = 1; } h.x = pd.x + dx / dd * lim; h.y = pd.y + dy / dd * lim; } }
  h.kind = (k % 5 == 4) ? 1 : ((k % 4 == 3) ? 2 : 0);
  h.w = h.kind == 1 ? 11.0f : (h.kind == 2 ? 4.5f : 7.0f + 2.0f * hash2(vi, k, 3)); h.d = h.kind == 1 ? 8.0f : (h.kind == 2 ? 4.0f : 6.0f + 1.5f * hash2(vi, k, 5));
  h.wall = hash2(vi, k, 23); h.roof = hash2(vi, k, 29); h.rot = hash2(vi, k, 37) * 0.6f - 0.3f; return h;
}
inline float villageMask(float x, float y) {
  float m = 0; for (int i = 0; i < VILLAGES; ++i) { Village v = village(i); float d = sqrtf((x - v.x) * (x - v.x) + (y - v.y) * (y - v.y)); m = fmaxf(m, 1 - sstep(55.0f, 95.0f, d)); } return m;
}
// ---- Ground use (what covers the ground at a point) ----
inline float flowerHill(float x, float y) {          // a few rounded hills covered in flowers, away from the pad, on the valley edge
  static const float cx[4] = {-60.0f, 250.0f, 40.0f, -290.0f}, cy[4] = {95.0f, -90.0f, -150.0f, -60.0f}, cr[4] = {50.0f, 60.0f, 45.0f, 50.0f};
  float m = 0; for (int i = 0; i < 4; ++i) { float d = sqrtf((x - cx[i]) * (x - cx[i]) + (y - cy[i]) * (y - cy[i])); m = fmaxf(m, 1 - sstep(cr[i] * 0.45f, cr[i], d)); } return m;
}
inline float terrainHeight(float x, float y);
inline float shapeHeight(float x, float y) {
  float h = baseHeight(x, y);
  float fh = flowerHill(x, y); h += fh * (9.0f + 4.0f * fbm(x * 0.03f, y * 0.03f, 2, 61));        // rounded flower hills
  float flat = 1 - sstep(PAD_R, PAD_R * 4.5f, sqrtf(x * x + y * y));                                 // landing area: smooth flat disc
  // roads and villages are levelled a little towards the local mean so they sit on the ground rather than cling to slopes
  h = h + (0.0f - h) * flat;
  // exactly flat inside the pad radius, no noise at all (the noise terms above are not zero there)
  float inner = 1 - sstep(PAD_R * 0.95f, PAD_R * 1.15f, sqrtf(x * x + y * y));
  return h * (1 - inner);
}
inline float waterCarve(float x, float y) {
  float c = RIVER_DEPTH * (1 - sstep(RIVER_HALF, RIVER_HALF + 6.0f, riverDist(x, y)));
  for (int i = 0; i < PONDS; ++i) { Pond p = pond(i); float d = sqrtf((x - p.x) * (x - p.x) + (y - p.y) * (y - p.y)); c = fmaxf(c, 1.6f * (1 - sstep(p.r * 0.85f, p.r * 1.35f, d))); }
  return c;
}
inline float terrainHeight(float x, float y) {
  float h = shapeHeight(x, y);
  h -= 0.35f * roadMask(x, y);     // a shallow cut for the dirt road
  h -= waterCarve(x, y);           // river bed and pond bowls
  return h;
}
inline float slopeAt(float x, float y) { const float e = 2.0f; float dx = (terrainHeight(x + e, y) - terrainHeight(x - e, y)) / (2 * e), dy = (terrainHeight(x, y + e) - terrainHeight(x, y - e)) / (2 * e); return sqrtf(dx * dx + dy * dy); }
// Water levels and the bridge deck (the river and ponds are carved into the ground; the surfaces sit a little below the banks).
inline float riverLevel(float x) { return shapeHeight(x, riverY(x)) - RIVER_DEPTH + 0.7f; }
inline float pondLevel(int i) { Pond p = pond(i); return shapeHeight(p.x, p.y) - 1.6f + 0.7f; }
inline float bridgeDeck(float x) { return shapeHeight(x, riverY(x)) + 0.15f; }
// ============================== Land use ==============================
// Each point belongs to exactly ONE zone, chosen by rules from (a) what is nearby (water, village, road) and (b) height and slope.
// Zones are separated by a hedge or a bank, never by a colour change alone, and each zone only allows its own vegetation.
//   priority (highest first):  water > road verge > village > riverbank > pond bank > flower hill > mountain bands > valley farmland > meadow
enum Zone : uint8_t { Z_WATER, Z_ROAD, Z_VILLAGE, Z_BANK, Z_FLOWER, Z_SNOW, Z_ROCK, Z_FOREST, Z_ALPINE, Z_FIELD, Z_MEADOW };
inline float waterDistance(float x, float y) {          // distance (m) to the nearest open water edge; negative inside
  float d = riverDist(x, y) - RIVER_HALF;
  for (int i = 0; i < PONDS; ++i) { Pond p = pond(i); float e = sqrtf((x - p.x) * (x - p.x) + (y - p.y) * (y - p.y)) - p.r; d = fminf(d, e); }
  return d;
}
// Farmland is laid out in a regular grid of parcels with HEDGES between them: parcels are 80 x 60 m, one crop per parcel,
// crops follow rules (grain near villages, grass on the outer edge, ploughed land only on the flat valley floor).
constexpr float PARCEL_X = 80.0f, PARCEL_Y = 60.0f, HEDGE_W = 1.4f;
inline int parcelCrop(int bx, int by, float x, float y) {      // 0 meadow, 1 wheat (gold), 2 green crop, 3 ploughed
  float r = hash2(bx, by, 83), vd = nearestVillageDist(x, y), vf = valleyDist(x, y);
  if (vf > VALLEY_HALF * 0.62f) return r < 0.7f ? 0 : 2;               // outer valley: mostly grass and a little green crop
  if (vd < 260.0f) return r < 0.45f ? 1 : (r < 0.80f ? 2 : 3);          // around villages: arable land
  return r < 0.35f ? 0 : (r < 0.60f ? 2 : (r < 0.85f ? 1 : 3));
}
inline bool onHedge(float x, float y) {
  float fx = fmodf(x, PARCEL_X); if (fx < 0) fx += PARCEL_X; float fy = fmodf(y, PARCEL_Y); if (fy < 0) fy += PARCEL_Y;
  return fx < HEDGE_W || fx > PARCEL_X - HEDGE_W || fy < HEDGE_W || fy > PARCEL_Y - HEDGE_W;
}
inline Zone zoneAt(float x, float y, float h) {
  if (waterDistance(x, y) < 0) return Z_WATER;
  if (roadDist(x, y) < ROAD_HALF * 1.9f) return Z_ROAD;                  // road plus verge (verge is drawn as grass strip)
  if (villageMask(x, y) > 0.6f) return Z_VILLAGE;
  if (waterDistance(x, y) < 5.0f) return Z_BANK;                         // reed / mud strip along the water
  if (flowerHill(x, y) > 0.35f) return Z_FLOWER;
  float sl = slopeAt(x, y);
  if (h > 430.0f) return Z_SNOW;
  if (h > 250.0f || sl > 0.95f) return Z_ROCK;
  if (h > 95.0f) return Z_FOREST;                                        // conifer belt
  if (h > 45.0f) return fbm(x * 0.01f, y * 0.01f, 2, 71) > 0.5f ? Z_FOREST : Z_ALPINE;   // alpine meadow with forest patches
  float vf = valleyDist(x, y);
  if (vf < VALLEY_HALF * 0.9f && h < 30.0f && sl < 0.12f) return Z_FIELD;
  return Z_MEADOW;
}
// Local variety INSIDE a zone only: tone, never a different zone's colour.
inline int fieldCropAt(float x, float y) { return parcelCrop((int)floorf(x / PARCEL_X), (int)floorf(y / PARCEL_Y), x, y); }

// ---- Vehicles: AI-driven along the roads. Pure function of time, so board and browser agree without any state. ----
enum VKind : uint8_t { V_CAR, V_TRUCK, V_TRACTOR, V_CART, V_BIKE };
struct Vehicle { float x, y, heading, speed; VKind kind; bool alive; };
constexpr int VEHICLES = 7;
inline void vehicleTrack(int i, float &roadId, float &dir, float &speed, float &phase, VKind &kind) {
  static const float rid[VEHICLES] = {0, 0, 0, 1, 2, 0, 1}, spd[VEHICLES] = {11.0f, 8.0f, 4.5f, 3.0f, 9.0f, 2.2f, 6.0f}, ph[VEHICLES] = {0.10f, 0.55f, 0.80f, 0.25f, 0.60f, 0.35f, 0.90f};
  static const VKind kd[VEHICLES] = {V_CAR, V_TRUCK, V_TRACTOR, V_CART, V_CAR, V_BIKE, V_TRACTOR};
  roadId = rid[i]; dir = (i % 2 == 0) ? 1.0f : -1.0f; speed = spd[i]; phase = ph[i]; kind = kd[i];
}
constexpr float ROAD_SPAN = 760.0f;                  // length of road each vehicle patrols
inline Vehicle vehicleAt(int i, float t) {
  float rid, dir, sp, ph; VKind k; vehicleTrack(i, rid, dir, sp, ph, k);
  const float SP = rid < 0.5f ? ROAD_SPAN : 280.0f;   // cross roads: only their valley section
  // ping-pong along the road, slowing at the ends and at village crossings (it "looks" ahead for traffic: queue behind slower vehicles)
  float s = fmodf(t * sp * dir + ph * SP * 2, SP * 2); if (s < 0) s += SP * 2; float u = s < SP ? s : SP * 2 - s;
  float pos = -SP * 0.5f + u, off = (dir > 0 ? 1.0f : -1.0f) * 2.0f * ((s < SP) ? 1 : -1);   // drives on its own side
  Vehicle v; v.kind = k; v.alive = true; v.speed = sp;
  float along = pos, ahead = pos + 1.0f * (s < SP ? 1 : -1);
  auto pt = [&](float a, float &px, float &py) {
    if (rid < 0.5f) { px = a; py = roadCurveY(0, a); } else { int id = rid < 1.5f ? 0 : 1; px = crossRoadX(id, a); py = a; } };
  float x0, y0, x1, y1; pt(along, x0, y0); pt(ahead, x1, y1);
  float hd = atan2f(y1 - y0, x1 - x0); v.heading = hd;
  v.x = x0 - sinf(hd) * off; v.y = y0 + cosf(hd) * off; return v;
}
}  // namespace wd
