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
  // 4. after the first tag the target flees and releases puffs; a puff stops within ~PUFF_DIST and lives PUFF_LIFE seconds
  { Game g; resetGame(g, 9); g.nextSpawn = 1e9f; Target &t = g.t[0]; t = Target(); t.state = EVADE; t.hits = 1; t.pos = {90, 0, 30}; t.puffCd = 0; t.goalAlt = 30;
    float maxd = 0; int made = 0; float firstSeen = -1, lastSeen = -1; V3 start = {0, 0, 0};
    for (float s = 0; s < 14; s += 0.01f) { step(g, pl, cam, false, 0.01f, 2000, ZONES, 3, flatGround, noSolid); int alive = 0; for (auto &p : g.p) if (p.alive) { ++alive; if (firstSeen < 0) { firstSeen = s; start = p.pos; } float d = len(sub(p.pos, start)); (void)d; } if (alive) { lastSeen = s; made = alive > made ? alive : made; }
      // the player stays away from the puffs here: move the drone out of the way
      pl.pos = {-500, 500, 30}; }
    CHECK(made >= 3, "a fan of puffs is released (%d at once)", made); CHECK(firstSeen >= 0, "puffs exist"); (void)maxd; (void)lastSeen;
    // a lone puff: speed falls and it stops
    Game h; resetGame(h, 2); h.nextSpawn = 1e9f; Puff &p = h.p[0]; p.alive = true; p.pos = {0, 0, 30}; p.vel = {PUFF_V0, 0, 0}; p.life = PUFF_LIFE; pl.pos = {-500, 500, 30}; Cam c2 = chaseCam(pl);
    float stopAt = -1, dist = 0; for (float s = 0; s < 9 && p.alive; s += 0.01f) { step(h, pl, c2, false, 0.01f, 2000, ZONES, 3, flatGround, noSolid); if (p.stopped && stopAt < 0) { stopAt = s; dist = p.pos.x; } }
    CHECK(stopAt > 0 && dist > 25 && dist < 55, "the puff stops after about %.0f m (got %.1f m at %.1f s)", PUFF_DIST, dist, stopAt);
    CHECK(!p.alive, "the puff is gone after its %.0f s life", PUFF_LIFE); }
  // 5. lives: a puff touching the drone costs a life, with a short grace period; at 0 lives the run is over
  { Game g; resetGame(g, 3); g.nextSpawn = 1e9f; fl::Drone d; d.pos = {0, 0, 30}; Cam c = chaseCam(d);
    g.p[0].alive = true; g.p[0].stopped = true; g.p[0].pos = {0.5f, 0, 30}; g.p[0].life = 5; g.p[1].alive = true; g.p[1].stopped = true; g.p[1].pos = {0.4f, 0, 30}; g.p[1].life = 5;
    step(g, d, c, false, 0.01f, 2000, ZONES, 3, flatGround, noSolid); CHECK(g.lives == 2, "one puff = one life (lives %d)", g.lives); CHECK(!g.p[0].alive || !g.p[1].alive, "the puff that touched is used up");
    CHECK(g.p[0].alive != g.p[1].alive, "only one puff counted inside the grace period"); }
  // 6. the speed of a tag round is only a little more than a fleeing target
  CHECK(MIS_SPEED == 38.0f && PUFF_V0 == 42.0f, "tag round 38 m/s and puffs 42 m/s (twice the first design)");
  { float R = MIS_SPEED / MIS_TURN; CHECK(R < 12.0f, "homing turn radius %.1f m is tight enough to catch a 14 m/s target", R); CHECK(MIS_SPEED * MIS_LIFE >= RANGE_MAX * 0.95f && MIS_SPEED * MIS_LIFE < RANGE_MAX * 1.1f, "a round flies about as far as the lock range (%.0f m vs %.0f m)", MIS_SPEED * MIS_LIFE, RANGE_MAX); }
  // 7. 2 s reload
  { Game g; resetGame(g, 4); g.nextSpawn = 1e9f; step(g, pl, cam, true, 0.01f, 2000, ZONES, 3, flatGround, noSolid); int n1 = 0; for (auto &m : g.m) n1 += m.alive; step(g, pl, cam, true, 0.01f, 2000, ZONES, 3, flatGround, noSolid); int n2 = 0; for (auto &m : g.m) n2 += m.alive;
    CHECK(n1 == 1 && n2 == 1, "second press during reload does nothing (%d, %d)", n1, n2); for (int s = 0; s < 205; ++s) step(g, pl, cam, false, 0.01f, 2000, ZONES, 3, flatGround, noSolid); step(g, pl, cam, true, 0.01f, 2000, ZONES, 3, flatGround, noSolid); int n3 = 0; for (auto &m : g.m) n3 += m.alive; CHECK(n3 == 2, "ready again after 2 s (%d)", n3); }
  // 8. JSON fits and parses as expected in size
  { Game g; resetGame(g, 8); for (int i = 0; i < MAXT; ++i) { g.t[i].state = EVADE; g.t[i].pos = {123.4f, -567.8f, 90.1f}; } for (auto &p : g.p) { p.alive = true; p.pos = {123.4f, -567.8f, 90.1f}; } for (auto &m : g.m) { m.alive = true; m.pos = {-1234.5f, -1234.5f, 123.4f}; m.vel = {-38.0f, -38.0f, -12.5f}; } char buf[1000]; int n = pack(g, buf, sizeof buf); printf("packed state, worst case (3 targets, 18 puffs, %d rounds): %d bytes\n", MAXM, n); CHECK(n < 960 && buf[n - 1] == '}', "state JSON fits the buffer (%d bytes)", n);
    int rounds = 0; for (int i = 0; i + 3 < n; ++i) if (buf[i] == '[' && buf[i + 1] >= '0' && buf[i + 1] <= '9' && buf[i + 2] == ',' ) ++rounds; (void)rounds; }
  // 9. several rounds can be in the air at once: fire every 2 s for 10 s, none is refused
  { Game g; resetGame(g, 6); g.nextSpawn = 1e9f; int fired = 0; for (int k = 0; k < 6; ++k) { for (int s = 0; s < 201; ++s) step(g, pl, cam, false, 0.01f, 5000, ZONES, 3, flatGround, noSolid); int before = 0; for (auto &m : g.m) before += m.alive; step(g, pl, cam, true, 0.01f, 5000, ZONES, 3, flatGround, noSolid); int after = 0; for (auto &m : g.m) after += m.alive; if (after > before) ++fired; }
    CHECK(fired == 6, "six shots in a row are all accepted (%d)", fired); }
  printf(fails ? "FAILED %d\n" : "ALL OK\n", fails); return fails != 0;
}
