#pragma once
// Target practice mode. Pure C++ (tests/practice_test.cpp runs it on a PC). The BOARD owns all state; the web page only draws what the board reports.
//   targets   flying drones that spawn in a few zones after a delay. They are never harmed: each one just COUNTS how often it was tagged.
//             after the 1st tag it drifts away from the player's lock box and now and then releases slow foam puffs behind it;
//             after the 4th tag it plays a fake burst, waits, and comes back at a spawn zone with the counter reset
//   tags      the player fires a tag round with BOOT (2 s reload): straight along the screen-centre line, or homing on a locked target
//   lock-on   a target kept inside the box [ ] on screen for 3 s is locked; leaving the box drops the lock
//   lives     3. A foam puff touching the drone costs one. (Hitting a wall or the ground is still a crash, handled in Flight.h.)
// Screen geometry is shared with the page: the page's chase camera is sent to the board, so the box is tested against exactly what is drawn.
#include <math.h>
#include <stdint.h>
#include <stdio.h>
#include "Flight.h"
namespace pr {
using fl::V3; using fl::len;
constexpr int MAXT = 3, MAXM = 6, MAXP = 25, T_HITS = 4, LIVES = 3, RING_N = 5;   // MAXP: up to 5 rings of RING_N orbs in the air at once (about 28 bytes each in the page packet: 25 orbs = 700 of the 1500)   // MAXM 6: a round lives 10.5 s and the reload is 2 s, so up to 6 can be in the air
constexpr float LOCK_T = 3.0f, RANGE_MIN = 10.0f, RANGE_MAX = 400.0f;   // lock-on distance: a target up to 400 m away can be locked
// The lock box is fixed to the DRONE: it is a window of angles around the direction the drone's nose points (heading + pitch), so it turns, tilts and climbs with the drone.
// Half size in radians (about 11 and 8 degrees). Its centre is the nose direction raised by BOX_UP so that on the screen it sits just above the drone.
constexpr float BOX_AZ = 0.19f, BOX_EL = 0.14f, BOX_UP = 0.07f;
constexpr float F_OVER_H = 0.9f, TILT = 0.22f, CYF = 0.40f;               // the page's camera: focal length 0.9 H, tilted down by TILT, projection centre at 0.40 H
// Tag rounds and foam puffs fly twice as fast as first designed (38 and 42 m/s). A homing round must still be able to turn onto a fleeing target, so its turn rate is raised too
// (rate ~ speed / turn radius: 4.4 rad/s gives a 8.6 m radius, tighter than a 14 m/s target can dodge), and its life is 10.5 s so a round flies up to about 400 m, as far as the lock-on range.
constexpr float MIS_SPEED = 38.0f, MIS_TURN = 4.4f, MIS_LIFE = 10.5f, RELOAD = 2.0f;
constexpr float T_CRUISE = 7.5f, T_FLEE = 14.0f, T_R = 1.4f, M_R = 0.45f, P_R = 1.4f, PL_R = 0.6f;
constexpr float PUFF_COOL = 5.0f, PUFF_LIFE = 8.0f, PUFF_V0 = 42.0f, PUFF_DIST = 38.0f,   // puffs start at 42 m/s and still stop after about 38 m (the braking is scaled with the speed)
   BURST_T = 1.6f, WAIT_T = 3.5f;
// The enemy's attack is a RING: RING_N energy orbs on a circle round the enemy, in the plane across the line to the player, flying at the player's position of the moment while the circle grows.
// The circle starts RING_R0 wide and widens at RING_GROW m/s, so by the time it reaches the player it is far wider than the drone: the player has to be INSIDE the hole to be safe.
constexpr float RING_SPEED = 18.0f, RING_R0 = 2.0f, RING_GROW = 1.6f, RING_LIFE = 9.0f;
enum State : uint8_t { IDLE = 0, EVADE = 1, BURST = 2, WAIT = 3 };
inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }
inline uint32_t xr(uint32_t &s) { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
inline float fr(uint32_t &s) { return (xr(s) & 0xFFFFFF) / 16777215.0f; }
inline V3 sc(V3 a, float k) { return {a.x * k, a.y * k, a.z * k}; }
inline V3 add(V3 a, V3 b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V3 sub(V3 a, V3 b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V3 unit(V3 a) { float l = len(a); return l > 1e-6f ? sc(a, 1 / l) : V3{1, 0, 0}; }
inline V3 crossv(V3 a, V3 b) { return {a.y * b.z - a.z * b.y, a.z * b.x - a.x * b.z, a.x * b.y - a.y * b.x}; }

struct Target { uint8_t state = WAIT; int hits = 0; V3 pos, vel; float yaw = 0, timer = 2.0f, puffCd = 0, flash = 0, goalAlt = 22, phase = 0, homeX = 0, homeY = 0; int zone = 0; };
struct Round { bool alive = false; V3 pos, vel; int target = -1; float life = 0; };
struct Puff { bool alive = false, stopped = false; V3 pos, vel; float life = 0; V3 c, u, v; float ang = 0, rad = 0; };   // an orb of a ring: pos = c + rad*(cos(ang)*u + sin(ang)*v); the ring centre c flies along vel
struct Game {
  Target t[MAXT]; Round m[MAXM]; Puff p[MAXP];
  int lives = LIVES; float reload = 0, invuln = 0, time = 0, nextSpawn = 8.0f; bool down = false;
  int lockIdx = -1; float lockT = 0; bool locked = false;
  int tags = 0, completed = 0; uint32_t rng = 7919; int ev = 0, evSeq = 0;      // ev: 1 fire, 2 tag, 3 burst, 4 player hit, 5 locked
};
struct Cam { V3 pos; float yaw = 0; };       // page convention: yaw = heading - 90 degrees
inline Cam chaseCam(const fl::Drone &d) { return {{d.pos.x - cosf(d.yaw) * 6.0f, d.pos.y - sinf(d.yaw) * 6.0f, d.pos.z + 3.6f}, d.yaw - 1.5707963f}; }   // 3.6 m above the drone: must equal CAM_UP in GamePage.h
// Screen position of a world point in units of the screen height, centred on the screen: sx right, sy up. False when behind the camera.
inline bool toScreen(const Cam &c, V3 p, float &sx, float &sy, float &depth) {
  float dx = p.x - c.pos.x, dy = p.y - c.pos.y, dz = p.z - c.pos.z, cs = cosf(-c.yaw), sn = sinf(-c.yaw);
  float rx = dx * cs - dy * sn, dep = dx * sn + dy * cs, ct = cosf(TILT), st = sinf(TILT);
  float up = dz * ct + dep * st, fwd = dep * ct - dz * st; if (fwd < 0.3f) return false;
  sx = rx / fwd * F_OVER_H; sy = up / fwd * F_OVER_H + (0.5f - CYF); depth = fwd; return true;
}
// Direction the drone's nose points: heading from yaw, elevation from pitch (positive pitch = nose DOWN in this project, so the nose elevation is -pitch). Roll does not move the nose.
inline void noseAngles(const fl::Drone &d, float &az, float &el) { az = d.yaw; el = -d.pitch + BOX_UP; }
inline float wrapA(float a) { while (a > 3.14159265f) a -= 6.2831853f; while (a < -3.14159265f) a += 6.2831853f; return a; }
// Angular offset of a world point as seen FROM THE DRONE, relative to the box centre: (daz, del) in radians, depth = distance
inline bool boxOffset(const fl::Drone &d, V3 p, float &daz, float &del, float &depth) {
  V3 r = sub(p, d.pos); float d2 = r.x * r.x + r.y * r.y + r.z * r.z; if (d2 < 0.25f) return false; depth = sqrtf(d2);
  float az, el; noseAngles(d, az, el);
  // cheap reject: further than 90 degrees off the nose can never be in a box or near it (callers test < 0.42 rad); saves two atan2f per far target
  if (r.x * cosf(az) + r.y * sinf(az) <= 0) { daz = 3.0f; del = 3.0f; return true; }
  float hd = sqrtf(r.x * r.x + r.y * r.y); daz = wrapA(atan2f(r.y, r.x) - az); del = atan2f(r.z, hd) - el; return true;
}
inline bool inBox(const fl::Drone &d, V3 p, float &depth) {
  float daz, del; if (!boxOffset(d, p, daz, del, depth)) return false;
  if (depth < RANGE_MIN || depth > RANGE_MAX) return false;
  return fabsf(daz) <= BOX_AZ && fabsf(del) <= BOX_EL && depth >= RANGE_MIN && depth <= RANGE_MAX;
}
// An unguided tag round leaves along the box centre: exactly where the nose points (plus BOX_UP), so what is inside the box is what it flies at.
inline V3 aimDir(const fl::Drone &d) { float az, el; noseAngles(d, az, el); float ce = cosf(el); return {cosf(az) * ce, sinf(az) * ce, sinf(el)}; }
inline void event(Game &g, int e) { g.ev = e; ++g.evSeq; }
inline void resetGame(Game &g, uint32_t seed) { g = Game(); g.rng = seed | 1; }

template <class Ground, class Solid>
inline void spawn(Game &g, const fl::Drone &pl, const float (*zones)[2], int nz, Ground ground, Solid solid) {
  int slot = -1; for (int i = 0; i < MAXT; ++i) if (g.t[i].state == WAIT && g.t[i].timer <= 0) { slot = i; break; } if (slot < 0 || nz <= 0) return;
  int best = -1; float bd = -1;
  for (int k = 0; k < nz; ++k) { bool used = false; for (int i = 0; i < MAXT; ++i) if (g.t[i].state != WAIT && g.t[i].zone == k) used = true; if (used) continue;
    float dx = zones[k][0] - pl.pos.x, dy = zones[k][1] - pl.pos.y, d = sqrtf(dx * dx + dy * dy); float score = (d < 70 ? d - 200 : d) + 60 * fr(g.rng); if (score > bd) { bd = score; best = k; } }
  if (best < 0) return;
  Target &t = g.t[slot]; t = Target(); t.state = IDLE; t.zone = best; t.homeX = zones[best][0]; t.homeY = zones[best][1]; t.goalAlt = 16 + 16 * fr(g.rng); t.phase = fr(g.rng) * 6.28f;
  t.pos = {t.homeX, t.homeY, ground(t.homeX, t.homeY) + t.goalAlt}; t.yaw = fr(g.rng) * 6.28f; t.puffCd = 2.0f;
  if (solid(t.pos.x, t.pos.y, t.pos.z)) t.pos.z += 14;
}
// One step. cam: the page's camera (or chaseCam). fire: true for one step after a BOOT tap. half: the play area half size (targets stay inside it).
template <class Ground, class Solid>
inline void step(Game &g, const fl::Drone &pl, const Cam &cam, bool fire, float dt, float half, const float (*zones)[2], int nz, Ground ground, Solid solid) {
  g.time += dt; if (g.reload > 0) g.reload -= dt; if (g.invuln > 0) g.invuln -= dt;
  int active = 0; for (auto &t : g.t) if (t.state == IDLE || t.state == EVADE) ++active;
  if (g.time >= g.nextSpawn && active < 2 && !g.down) { spawn(g, pl, zones, nz, ground, solid); g.nextSpawn = g.time + 16.0f + 10.0f * fr(g.rng); }
  // ---- targets ----
  for (int i = 0; i < MAXT; ++i) { Target &t = g.t[i];
    if (t.flash > 0) t.flash -= dt;
    if (t.state == WAIT) { t.timer -= dt; continue; }
    if (t.state == BURST) { t.timer -= dt; if (t.timer <= 0) { t.state = WAIT; t.timer = WAIT_T; } continue; }
    t.phase += dt; V3 toP = sub(pl.pos, t.pos); float dist = len(toP); V3 want = {0, 0, 0}; float speed = T_CRUISE;
    if (t.state == IDLE) { float a = t.phase * 0.22f; V3 home = {t.homeX + cosf(a) * 40.0f, t.homeY + sinf(a * 1.3f) * 40.0f, 0}; want = unit({home.x - t.pos.x, home.y - t.pos.y, 0}); speed = T_CRUISE * 0.6f; }
    else {
      V3 away = unit({-toP.x, -toP.y, 0}); V3 side = unit(crossv(away, {0, 0, 1})); float sgn = sinf(t.phase * 0.8f + i) > 0 ? 1.f : -1.f;
      float daz, del, dp; V3 evade = {0, 0, 0};
      if (boxOffset(pl, t.pos, daz, del, dp) && fabsf(daz) < BOX_AZ * 2.2f && fabsf(del) < BOX_EL * 2.2f) { evade = add(sc(side, daz >= 0 ? -1.5f : 1.5f), {0, 0, del > 0 ? -0.3f : 0.3f}); }   // step out of the lock box (sideways, away from its centre)
      want = add(add(away, sc(side, 0.4f * sgn)), evade); speed = T_FLEE; if (dist > 320) speed = T_CRUISE;
      t.puffCd -= dt;
      if (t.puffCd <= 0 && dist < 200 && dist > 20 && !g.down) {   // fire a ring of orbs toward the player
        V3 back = unit(toP), up0 = fabsf(back.z) > 0.95f ? V3{1, 0, 0} : V3{0, 0, 1}, u = unit(crossv(back, up0)), v = unit(crossv(back, u)); int made = 0;
        for (int k = 0; k < RING_N; ++k) for (auto &p : g.p) if (!p.alive) { p.alive = true; p.stopped = false; p.life = RING_LIFE; p.c = t.pos; p.u = u; p.v = v; p.ang = 6.2831853f * k / RING_N; p.rad = RING_R0;
            p.vel = sc(back, RING_SPEED); p.pos = add(p.c, add(sc(u, cosf(p.ang) * p.rad), sc(v, sinf(p.ang) * p.rad))); ++made; break; }
        t.puffCd = PUFF_COOL; }
    }
    if (fabsf(t.pos.x) > half - 50 || fabsf(t.pos.y) > half - 50) want = add(want, unit({-t.pos.x, -t.pos.y, 0}));   // stay inside the map
    V3 dir = unit(want.x * want.x + want.y * want.y > 1e-6f ? want : V3{cosf(t.yaw), sinf(t.yaw), 0});
    for (int k = 1; k <= 3; ++k) { V3 pr = add(t.pos, sc(dir, 7.0f * k)); if (solid(pr.x, pr.y, pr.z) || pr.z < ground(pr.x, pr.y) + 4) { want = add(want, add(sc({-dir.y, dir.x, 0}, 1.3f), {0, 0, 1.3f})); break; } }
    float gz = ground(t.pos.x, t.pos.y); want.z += clampf((gz + t.goalAlt - t.pos.z) * 0.18f, -0.8f, 0.9f);
    V3 tv = sc(unit(want), speed); float k = 1 - expf(-dt * 1.7f); t.vel = add(t.vel, sc(sub(tv, t.vel), k));
    V3 np = add(t.pos, sc(t.vel, dt));
    if (!solid(np.x, np.y, np.z) && np.z > ground(np.x, np.y) + 1.5f) t.pos = np; else t.vel = add(sc(t.vel, 0.2f), {0, 0, 2.0f});
    if (t.vel.x * t.vel.x + t.vel.y * t.vel.y > 0.25f) t.yaw = atan2f(t.vel.y, t.vel.x);
  }
  // ---- lock-on ----
  { int cand = -1; float bd = 1e9f;
    for (int i = 0; i < MAXT; ++i) { if (g.t[i].state != IDLE && g.t[i].state != EVADE) continue; float d; if (inBox(pl, g.t[i].pos, d) && d < bd) { bd = d; cand = i; } }
    if (g.lockIdx >= 0 && g.t[g.lockIdx].state != IDLE && g.t[g.lockIdx].state != EVADE) { g.lockIdx = -1; g.lockT = 0; g.locked = false; }
    if (g.locked) { float d; if (!(g.lockIdx >= 0 && inBox(pl, g.t[g.lockIdx].pos, d))) { g.locked = false; g.lockIdx = -1; g.lockT = 0; } }
    else if (cand >= 0 && cand == g.lockIdx) { g.lockT += dt; if (g.lockT >= LOCK_T) { g.lockT = LOCK_T; g.locked = true; event(g, 5); } }
    else { g.lockIdx = cand; g.lockT = 0; } }
  // ---- fire ----
  if (fire && g.reload <= 0 && !g.down) for (auto &m : g.m) if (!m.alive) {
    m.alive = true; m.life = MIS_LIFE; m.target = g.locked ? g.lockIdx : -1; V3 a = aimDir(pl);
    m.pos = add(pl.pos, sc(a, 1.2f)); m.vel = sc(a, MIS_SPEED); g.reload = RELOAD; event(g, 1); break; }
  // ---- tag rounds ----
  for (auto &m : g.m) { if (!m.alive) continue; m.life -= dt; if (m.life <= 0) { m.alive = false; continue; }
    if (m.target >= 0 && (g.t[m.target].state == IDLE || g.t[m.target].state == EVADE)) { V3 v = unit(m.vel), w = unit(sub(g.t[m.target].pos, m.pos)); m.vel = sc(unit(add(v, sc(sub(w, v), clampf(MIS_TURN * dt, 0, 1)))), MIS_SPEED); }
    V3 np = add(m.pos, sc(m.vel, dt));
    if (solid(np.x, np.y, np.z) || np.z < ground(np.x, np.y)) { m.alive = false; continue; }
    m.pos = np;
    for (int i = 0; i < MAXT; ++i) { Target &t = g.t[i]; if (t.state != IDLE && t.state != EVADE) continue; if (len(sub(t.pos, m.pos)) > T_R + M_R) continue;
      m.alive = false; ++t.hits; ++g.tags; t.flash = 0.35f; t.state = EVADE; t.puffCd = fminf(t.puffCd, 1.5f); event(g, 2);
      if (t.hits >= T_HITS) { t.state = BURST; t.timer = BURST_T; t.vel = V3{}; ++g.completed; event(g, 3); if (g.lockIdx == i) { g.lockIdx = -1; g.locked = false; g.lockT = 0; } }
      break; } }
  // ---- ring orbs: the ring centre flies straight, the circle widens; an orb ends on a wall or the ground, or when its life is over. A ring orb touching the drone costs a life. ----
  for (auto &p : g.p) { if (!p.alive) continue; p.life -= dt; if (p.life <= 0) { p.alive = false; continue; }
    p.c = add(p.c, sc(p.vel, dt)); p.rad += RING_GROW * dt;
    V3 np = add(p.c, add(sc(p.u, cosf(p.ang) * p.rad), sc(p.v, sinf(p.ang) * p.rad)));
    if (solid(np.x, np.y, np.z) || np.z < ground(np.x, np.y)) { p.alive = false; continue; }
    p.pos = np;
    if (!pl.crashed && !g.down && g.invuln <= 0 && len(sub(pl.pos, p.pos)) < P_R + PL_R) { p.alive = false; --g.lives; g.invuln = 1.2f; event(g, 4); if (g.lives <= 0) g.down = true; } }
}
// ---- what the page needs, as JSON text: compact numbers, fixed slots so the page can interpolate between packets ----
inline int pack(const Game &g, char *buf, int cap) {
  int n = snprintf(buf, cap, "{\"l\":%d,\"r\":%.1f,\"li\":%d,\"lt\":%.2f,\"lk\":%d,\"ev\":%d,\"es\":%d,\"tg\":%d,\"T\":[", g.lives, g.reload > 0 ? g.reload : 0, g.lockIdx, g.lockT, g.locked ? 1 : 0, g.ev, g.evSeq, g.tags);
  for (int i = 0; i < MAXT && n < cap - 120; ++i) { const Target &t = g.t[i]; n += snprintf(buf + n, cap - n, "%s[%d,%d,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f]", i ? "," : "", t.state, t.hits, t.pos.x, t.pos.y, t.pos.z, t.vel.x, t.vel.y, t.vel.z, t.yaw, t.state == BURST ? t.timer : 0.0f); }
  n += snprintf(buf + n, cap - n, "],\"M\":[");
  { bool first = true; for (int i = 0; i < MAXM && n < cap - 80; ++i) { const Round &m = g.m[i]; if (!m.alive) continue; n += snprintf(buf + n, cap - n, "%s[%d,%.1f,%.1f,%.1f,%.1f,%.1f,%.1f]", first ? "" : ",", i, m.pos.x, m.pos.y, m.pos.z, m.vel.x, m.vel.y, m.vel.z); first = false; } }
  n += snprintf(buf + n, cap - n, "],\"P\":[");
  { bool first = true; for (int i = 0; i < MAXP && n < cap - 40; ++i) { const Puff &p = g.p[i]; if (!p.alive) continue; n += snprintf(buf + n, cap - n, "%s[%.0f,%.0f,%.0f]", first ? "" : ",", p.pos.x, p.pos.y, p.pos.z); first = false; } }
  n += snprintf(buf + n, cap - n, "]}");
  return n < cap ? n : cap - 1;
}
}  // namespace pr
