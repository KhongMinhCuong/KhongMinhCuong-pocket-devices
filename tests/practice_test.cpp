// Build/run: g++ -std=c++17 -O2 -o /tmp/practice_test tests/practice_test.cpp && /tmp/practice_test
#include <stdio.h>
#include "../Practice.h"
using namespace pr;
static int fails = 0;
#define CHECK(c, ...) do { if (!(c)) { ++fails; printf("FAIL: "); printf(__VA_ARGS__); printf("\n"); } } while (0)
static float flatGround(float, float) { return 0; }
static bool noSolid(float, float, float) { return false; }
static const float ZONES[3][2] = {{200, 0}, {-200, 100}, {0, -250}};
int main() {
  fl::Drone pl; pl.pos = {0, 0, 30}; pl.yaw = 0;                       // heading east
  Cam cam = chaseCam(pl);
  // 1. the box belongs to the DRONE: its centre is where the nose points. A point straight along the aim direction is at the centre of the box; turning the drone moves the box with it.
  { V3 a = aimDir(pl); V3 p = pl.pos; p.x += a.x * 90; p.y += a.y * 90; p.z += a.z * 90; float daz, del, dep; bool ok = boxOffset(pl, p, daz, del, dep);
    CHECK(ok && fabsf(daz) < 0.001f && fabsf(del) < 0.001f, "aim must cross the box centre (daz %.4f del %.4f)", daz, del);
    fl::Drone t2 = pl; t2.yaw = 1.0f; V3 a2 = aimDir(t2); V3 q = t2.pos; q.x += a2.x * 90; q.y += a2.y * 90; q.z += a2.z * 90; float f, g2, h;
    CHECK(boxOffset(t2, q, f, g2, h) && fabsf(f) < 0.001f && inBox(t2, q, h) && !inBox(pl, q, h), "after turning 1 rad the box moved with the drone (old box no longer holds that point)");
    fl::Drone t3 = pl; t3.pitch = 0.3f; V3 a3 = aimDir(t3); CHECK(a3.z < a.z - 0.2f, "nose down (positive pitch) lowers the box (%.2f vs %.2f)", a3.z, a.z);
    fl::Drone t4 = pl; t4.roll = 0.6f; V3 a4 = aimDir(t4); CHECK(fabsf(a4.z - a.z) < 1e-4f, "banking alone does not move the box");
    // the half angles: a point 10 deg to the side is inside, 13 deg is outside
    auto at = [&](float azOff, float elOff) { float az, el; noseAngles(pl, az, el); float ce = cosf(el + elOff); return V3{pl.pos.x + cosf(az + azOff) * ce * 80, pl.pos.y + sinf(az + azOff) * ce * 80, pl.pos.z + sinf(el + elOff) * 80}; };
    CHECK(inBox(pl, at(0.17f, 0), h) && !inBox(pl, at(0.21f, 0), h), "box half width is about 0.19 rad"); float hh2; CHECK(inBox(pl, at(0, 0.12f), hh2), "inside vertically"); }
  // 2. lock: a target held in the box for 3 s is locked, 2.9 s is not; leaving the box drops the lock
  { Game g; resetGame(g, 1); g.nextSpawn = 1e9f; Target &t = g.t[0]; t = Target(); t.state = IDLE; t.pos = {80, 0, 30 + 80 * aimDir(pl).z}; t.homeX = 80; t.homeY = 0; t.goalAlt = 30;
    float held = 0; bool lockedBefore = false;
    for (float s = 0; s < 3.5f; s += 0.01f) { t.pos = {80, 0, 30 + 80 * aimDir(pl).z}; t.vel = V3{}; step(g, pl, cam, false, 0.01f, 2000, ZONES, 3, flatGround, noSolid); held += 0.01f; if (held < 2.9f && g.locked) lockedBefore = true; }
    CHECK(!lockedBefore, "must not lock before 3 s"); CHECK(g.locked && g.lockIdx == 0, "locked after 3 s in the box");
    t.pos = {80, 40, 30}; step(g, pl, cam, false, 0.01f, 2000, ZONES, 3, flatGround, noSolid); CHECK(!g.locked, "leaving the box drops the lock");
    // turning the drone away also drops it, because the box turns with the drone
    Game h2; resetGame(h2, 1); h2.nextSpawn = 1e9f; h2.t[0] = Target(); h2.t[0].state = IDLE; h2.t[0].pos = {80, 0, 30 + 80 * aimDir(pl).z}; fl::Drone turned = pl; bool lk = false;
    for (float s = 0; s < 3.5f; s += 0.01f) { h2.t[0].pos = {80, 0, 30 + 80 * aimDir(pl).z}; h2.t[0].vel = V3{}; step(h2, s < 3.2f ? pl : turned, cam, false, 0.01f, 2000, ZONES, 3, flatGround, noSolid); if (s > 3.0f && s < 3.2f) lk = lk || h2.locked; if (s >= 3.2f) turned.yaw += 0.02f; }
    CHECK(lk && !h2.locked, "locked at 3 s, then dropped once the drone turned away"); }
  // 3. four tags: the 4th plays a burst, then the target waits, then comes back at a spawn zone with 0 hits; the target is never "removed" for good
  { Game g; resetGame(g, 5); g.nextSpawn = 1e9f; Target &t = g.t[0]; t = Target(); t.state = IDLE; t.pos = {60, 0, 30 + 60 * aimDir(pl).z}; t.homeX = 60; t.timer = 0;
    int bursts = 0; float t0 = 0;
    for (int k = 0; k < 4; ++k) { g.reload = 0; t.vel = V3{}; t.pos = {60, 0, 30 + 60 * aimDir(pl).z}; if (k) t.state = EVADE; V3 keep = t.pos; step(g, pl, cam, true, 0.01f, 2000, ZONES, 3, flatGround, noSolid);
      for (int s = 0; s < 500; ++s) { g.t[0].pos = keep; g.t[0].vel = V3{}; step(g, pl, cam, false, 0.01f, 2000, ZONES, 3, flatGround, noSolid); if (g.t[0].hits > k || g.t[0].state == BURST) break; } if (g.t[0].state == BURST) ++bursts; }
    CHECK(g.completed == 1 && g.t[0].state == BURST, "4th tag starts the burst (completed %d state %d hits %d)", g.completed, g.t[0].state, g.t[0].hits);
    float tt = 0; while (g.t[0].state == BURST && tt < 5) { step(g, pl, cam, false, 0.01f, 2000, ZONES, 3, flatGround, noSolid); tt += 0.01f; }
    CHECK(tt > 1.4f && tt < 1.8f, "burst lasts about %.1f s (got %.2f)", BURST_T, tt);
    CHECK(g.t[0].state == WAIT, "after the burst it waits"); g.nextSpawn = g.time; for (int s = 0; s < 600; ++s) step(g, pl, cam, false, 0.01f, 2000, ZONES, 3, flatGround, noSolid);
    int back = -1; for (int i = 0; i < MAXT; ++i) if (g.t[i].state == IDLE) back = i;
    CHECK(back >= 0 && g.t[back].hits == 0, "a target is back at a spawn zone with 0 hits"); (void)t0; (void)bursts; }
  // 4. the enemy fires a RING: RING_N orbs on one circle, perpendicular to the line to the player, centred on the enemy, widening as it flies
  { Game g; resetGame(g, 9); g.nextSpawn = 1e9f; Target &t = g.t[0]; t = Target(); t.state = EVADE; t.hits = 1; t.pos = {120, 0, 30}; t.puffCd = 0; t.goalAlt = 30; pl.pos = {0, 0, 30};
    int made = 0; V3 c0 = {0, 0, 0}; float rad0 = 0, planeErr = 0; bool got = false;
    for (float s = 0; s < 3 && !got; s += 0.01f) { step(g, pl, cam, false, 0.01f, 2000, ZONES, 3, flatGround, noSolid); made = 0; for (auto &p : g.p) if (p.alive) ++made; if (made >= RING_N) got = true; }   // the player is 120 m away: inside the 20..200 m firing window
    CHECK(made == RING_N, "one ring is RING_N = %d orbs (got %d)", RING_N, made);
    V3 cen = {0, 0, 0}; int k = 0; for (auto &p : g.p) if (p.alive) { cen = add(cen, p.pos); ++k; } if (k) cen = sc(cen, 1.0f / k);
    float rmin = 1e9f, rmax = 0; V3 ax = unit(sub(pl.pos, t.pos)); for (auto &p : g.p) if (p.alive) { float r = len(sub(p.pos, cen)); rmin = fminf(rmin, r); rmax = fmaxf(rmax, r); planeErr = fmaxf(planeErr, fabsf(fl::dot(sub(p.pos, cen), ax))); }
    CHECK(rmax - rmin < 0.05f, "all orbs sit on one circle (radius %.3f .. %.3f)", rmin, rmax); CHECK(planeErr < 0.3f, "the circle is flat, across the line to the player (off-plane %.3f m)", planeErr); (void)c0; (void)rad0;
    // it widens while it flies
    Game h = g; float r1 = 0; for (auto &p : h.p) if (p.alive) { r1 = p.rad; break; } for (int i = 0; i < 100; ++i) step(h, pl, cam, false, 0.01f, 2000, ZONES, 3, flatGround, noSolid); float r2 = 0; for (auto &p : h.p) if (p.alive) { r2 = p.rad; break; }
    CHECK(r2 > r1 + 1.0f, "the circle widens (radius %.2f -> %.2f after 1 s)", r1, r2); }
  // 4b. the hole in the middle is a way through: a drone sitting on the ring's axis is never hit, one on the ring itself is
  { Game g; resetGame(g, 4); g.nextSpawn = 1e9f; fl::Drone d; d.pos = {60, 0, 30}; Cam c = chaseCam(d);
    Target &t = g.t[0]; t = Target(); t.state = EVADE; t.hits = 1; t.pos = {0, 0, 30}; t.puffCd = 0; t.goalAlt = 30; t.vel = {0, 0, 0};
    for (float s = 0; s < 6; s += 0.002f) { step(g, d, c, false, 0.002f, 2000, ZONES, 3, flatGround, noSolid); t.pos = {0, 0, 30}; if (g.lives < LIVES) break; }
    CHECK(g.lives == LIVES, "the drone in the centre of the ring is not hit (lives %d)", g.lives);
    Game h; resetGame(h, 5); h.nextSpawn = 1e9f; fl::Drone d2; d2.pos = {60, 0, 30}; Cam c2 = chaseCam(d2); Target &t2 = h.t[0]; t2 = Target(); t2.state = EVADE; t2.hits = 1; t2.pos = {0, 0, 30}; t2.puffCd = 0; t2.goalAlt = 30;
    bool hit = false; for (float s = 0; s < 6 && !hit; s += 0.002f) { step(h, d2, c2, false, 0.002f, 2000, ZONES, 3, flatGround, noSolid); t2.pos = {0, 0, 30};
      float rr = 0; for (auto &p : h.p) if (p.alive) { rr = p.rad; break; }   // keep the drone ON the ring: slide it to the circle of the orbs, in front of the orbs' side
      if (rr > 0) { for (auto &p : h.p) if (p.alive) { d2.pos = {p.pos.x, p.pos.y, p.pos.z}; break; } } hit = h.lives < LIVES; }
    CHECK(hit, "a drone placed on an orb loses a life"); }
  // 5. lives: a puff touching the drone costs a life, with a short grace period; at 0 lives the run is over
  { Game g; resetGame(g, 3); g.nextSpawn = 1e9f; fl::Drone d; d.pos = {0, 0, 30}; Cam c = chaseCam(d);
    for (int i = 0; i < 2; ++i) { Puff &o = g.p[i]; o.alive = true; o.life = 5; o.c = {0.5f - 0.1f * i, 0, 30}; o.u = {0, 1, 0}; o.v = {0, 0, 1}; o.rad = 0; o.ang = 0; o.vel = {0, 0, 0}; o.pos = o.c; }   // two orbs on the drone at once: still only one life
    step(g, d, c, false, 0.01f, 2000, ZONES, 3, flatGround, noSolid); CHECK(g.lives == 2, "one orb = one life (lives %d)", g.lives); CHECK(!g.p[0].alive || !g.p[1].alive, "the orb that touched is used up");
    CHECK(g.p[0].alive != g.p[1].alive, "only one orb counted inside the grace period"); }
  // 6. the speed of a tag round is only a little more than a fleeing target
  CHECK(MIS_SPEED == 38.0f && PUFF_V0 == 42.0f, "tag round 38 m/s and puffs 42 m/s (twice the first design)");
  { float R = MIS_SPEED / MIS_TURN; CHECK(R < 12.0f, "homing turn radius %.1f m is tight enough to catch a 14 m/s target", R); CHECK(MIS_SPEED * MIS_LIFE >= RANGE_MAX * 0.95f && MIS_SPEED * MIS_LIFE < RANGE_MAX * 1.1f, "a round flies about as far as the lock range (%.0f m vs %.0f m)", MIS_SPEED * MIS_LIFE, RANGE_MAX); }
  // 7. 2 s reload
  { Game g; resetGame(g, 4); g.nextSpawn = 1e9f; step(g, pl, cam, true, 0.01f, 2000, ZONES, 3, flatGround, noSolid); int n1 = 0; for (auto &m : g.m) n1 += m.alive; step(g, pl, cam, true, 0.01f, 2000, ZONES, 3, flatGround, noSolid); int n2 = 0; for (auto &m : g.m) n2 += m.alive;
    CHECK(n1 == 1 && n2 == 1, "second press during reload does nothing (%d, %d)", n1, n2); for (int s = 0; s < 205; ++s) step(g, pl, cam, false, 0.01f, 2000, ZONES, 3, flatGround, noSolid); step(g, pl, cam, true, 0.01f, 2000, ZONES, 3, flatGround, noSolid); int n3 = 0; for (auto &m : g.m) n3 += m.alive; CHECK(n3 == 2, "ready again after 2 s (%d)", n3); }
  // 8. JSON fits and parses as expected in size
  { Game g; resetGame(g, 8); for (int i = 0; i < MAXT; ++i) { g.t[i].state = EVADE; g.t[i].pos = {123.4f, -567.8f, 90.1f}; } for (auto &p : g.p) { p.alive = true; p.pos = {123.4f, -567.8f, 90.1f}; } for (auto &m : g.m) { m.alive = true; m.pos = {-1234.5f, -1234.5f, 123.4f}; m.vel = {-38.0f, -38.0f, -12.5f}; } char buf[1000]; int n = pack(g, buf, sizeof buf); printf("packed state, worst case (3 targets, %d ring orbs, %d rounds): %d bytes\n", MAXP, MAXM, n); CHECK(n < 960 && buf[n - 1] == '}', "state JSON fits the buffer (%d bytes)", n);
    int rounds = 0; for (int i = 0; i + 3 < n; ++i) if (buf[i] == '[' && buf[i + 1] >= '0' && buf[i + 1] <= '9' && buf[i + 2] == ',' ) ++rounds; (void)rounds; }
  // 9. several rounds can be in the air at once: fire every 2 s for 10 s, none is refused
  { Game g; resetGame(g, 6); g.nextSpawn = 1e9f; int fired = 0; for (int k = 0; k < 6; ++k) { for (int s = 0; s < 201; ++s) step(g, pl, cam, false, 0.01f, 5000, ZONES, 3, flatGround, noSolid); int before = 0; for (auto &m : g.m) before += m.alive; step(g, pl, cam, true, 0.01f, 5000, ZONES, 3, flatGround, noSolid); int after = 0; for (auto &m : g.m) after += m.alive; if (after > before) ++fired; }
    CHECK(fired == 6, "six shots in a row are all accepted (%d)", fired); }
  printf(fails ? "FAILED %d\n" : "ALL OK\n", fails); return fails != 0;
}
