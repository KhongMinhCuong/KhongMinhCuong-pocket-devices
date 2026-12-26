#pragma once
// Magnetometer (GY-273 = HMC5883L, or a QMC5883L sold under the same name). Pure C++ for the maths (tests/compass_test.cpp runs it on a PC);
// the bus access is in CompassBus.h.
//   * calibration  fits the offset (hard iron) and a 3x3 matrix (soft iron) that turn the raw readings of a board turned through all directions into a sphere
//   * quality      reports how round the sphere is and how much of the sky was covered, so a bad calibration is visible
//   * heading      tilt-compensated yaw from the calibrated field and the board's roll / pitch
//   * fusion       pulls the gyro yaw very slowly towards the compass heading; a sample is ignored when its strength is off (a loud speaker, a steel desk)
#include <math.h>
#include <stdint.h>
namespace mag {
struct V { float x = 0, y = 0, z = 0; };
inline V operator+(V a, V b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
inline V operator-(V a, V b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
inline V operator*(V a, float s) { return {a.x * s, a.y * s, a.z * s}; }
inline float dot(V a, V b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
inline float len(V a) { return sqrtf(dot(a, a)); }
struct Mat { float m[3][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}}; };
inline V apply(const Mat &A, V v) { return {A.m[0][0] * v.x + A.m[0][1] * v.y + A.m[0][2] * v.z, A.m[1][0] * v.x + A.m[1][1] * v.y + A.m[1][2] * v.z, A.m[2][0] * v.x + A.m[2][1] * v.y + A.m[2][2] * v.z}; }

// Calibration result: calibrated = A * (raw - offset), scaled so that a full turn gives a sphere of radius `radius` (the field strength, in the sensor's own unit).
struct Cal { V offset; Mat A; float radius = 1; bool valid = false; float roundness = 0, coverage = 0, roundTrim = 0; int samples = 0, dropped = 0; float octR[8] = {0, 0, 0, 0, 0, 0, 0, 0}; int octN[8] = {0, 0, 0, 0, 0, 0, 0, 0}; };
inline V calibrate(const Cal &c, V raw) { return apply(c.A, raw - c.offset); }

// ---- ellipsoid fit by an iterative method that needs no matrix library: each pass finds the centre of the cloud and an axis scaling, then refines ----
// Collects up to MAXS points spread over the sphere (a new point is kept only when it is far enough from every kept point, so one orientation cannot fill the buffer).
constexpr int MAXS = 260;
struct Collector {
  V p[MAXS]; int n = 0; V lastKept; float minGap = 0; int rejectedFar = 0;
  void reset() { n = 0; rejectedFar = 0; }
  // A reading is kept only when it is far enough from every kept point (so one orientation cannot fill the buffer) AND it is not an outlier. "Far enough" is a tenth of the cloud's size, and the
  // size is measured with percentiles, not min / max: one loud spike (a phone, a magnet passing by: 230..900 uT against a 43 uT field) used to stretch the size 10x so almost every later
  // reading counted as "too close" and calibration ended with 36 points. An outlier is a reading more than 2.5 x the median distance from the median centre of the kept points.
  bool add(V v) {
    if (n < 8) { p[n++] = v; return true; }
    float xs[MAXS], ys[MAXS], zs[MAXS]; for (int i = 0; i < n; ++i) { xs[i] = p[i].x; ys[i] = p[i].y; zs[i] = p[i].z; }
    auto med = [&](float *a) { float b[MAXS]; for (int i = 0; i < n; ++i) b[i] = a[i]; for (int i = 1; i < n; ++i) { float t = b[i]; int k = i - 1; while (k >= 0 && b[k] > t) { b[k + 1] = b[k]; --k; } b[k + 1] = t; } return b[n / 2]; };
    V c = {med(xs), med(ys), med(zs)}; float ds[MAXS]; for (int i = 0; i < n; ++i) ds[i] = len(p[i] - c);
    float md; { float b[MAXS]; for (int i = 0; i < n; ++i) b[i] = ds[i]; for (int i = 1; i < n; ++i) { float t = b[i]; int k = i - 1; while (k >= 0 && b[k] > t) { b[k + 1] = b[k]; --k; } b[k + 1] = t; } md = b[n / 2]; }
    if (len(v - c) > 2.5f * md + 8.0f) { ++rejectedFar; return false; }   // an outlier: ignore it, never let it set the scale
    float gapMin = 1e9f; for (int i = 0; i < n; ++i) { float d = len(v - p[i]); if (d < gapMin) gapMin = d; }
    float need = fmaxf(md * 0.20f, 1e-3f);   // a fifth of the median radius of the cloud (a tenth of its diameter)
    if (gapMin < need) return false;
    if (n < MAXS) { p[n++] = v; return true; }
    // full: the new point is farther than `need` from every kept point, so it brings a new direction. Drop the kept point that has the nearest neighbour (the most redundant one) and take it.
    int worst = 0; float wd = 1e9f; for (int i = 0; i < n; ++i) { float nn = 1e9f; for (int j = 0; j < n; ++j) if (j != i) { float d = len(p[i] - p[j]); if (d < nn) nn = d; } if (nn < wd) { wd = nn; worst = i; } }
    if (wd >= gapMin) return false;   // every kept point is at least as isolated as the new one: nothing to gain
    p[worst] = v; return true;
  }
};
// ---- calibration coverage: which of the 26 directions the kept points have reached ----
// The field seen from the board turns as the board turns. Relative to the centre of the point cloud, its direction falls in one of 26 cells (each axis is +, - or ~0, threshold 0.38 of the
// unit vector; the 27th, all ~0, cannot happen). A fit is only as good as the directions it has seen, so the board shows these cells and ticks each one that has a point.
inline int cellOf(V d) {
  float l = len(d); if (l < 1e-6f) return -1; float x = d.x / l, y = d.y / l, z = d.z / l;
  int sx = x > 0.38f ? 1 : x < -0.38f ? -1 : 0, sy = y > 0.38f ? 1 : y < -0.38f ? -1 : 0, sz = z > 0.38f ? 1 : z < -0.38f ? -1 : 0;
  return (sx + 1) + 3 * (sy + 1) + 9 * (sz + 1);
}
// toBoard maps a vector from the module's axes to the board's axes (x toward the top of the screen, y left, z out of the screen). Returns how many cells are lit (0..26).
template <class F> inline int coverage(const V *p, int n, F toBoard, bool cell[27], V *centreOut = nullptr, float *radiusOut = nullptr) {
  for (int i = 0; i < 27; ++i) cell[i] = false; if (n < 12) return 0;
  // The centre of the sphere is the iterative (hard-iron) centre, the same one fit() starts from: a few steps that make the distances from it as equal as possible. The min/max box of the points
  // moves with every new extreme point and made cells flicker out as more points arrived; this centre settles as the cloud fills out.
  V c = {0, 0, 0}; for (int i = 0; i < n; ++i) c = c + p[i]; c = c * (1.0f / n);
  for (int it = 0; it < 40; ++it) { float rm = 0; for (int i = 0; i < n; ++i) rm += len(p[i] - c); rm /= n; V g = {0, 0, 0}; for (int i = 0; i < n; ++i) { V d = p[i] - c; float r = len(d); if (r > 1e-6f) g = g + d * ((r - rm) / r); } c = c + g * (1.0f / n); }
  float R = 0; for (int i = 0; i < n; ++i) R += len(p[i] - c); R /= n;
  if (centreOut) *centreOut = c; if (radiusOut) *radiusOut = R;
  int k = 0;
  for (int i = 0; i < n; ++i) { V d = toBoard(p[i] - c); if (len(d) < 0.5f * R) continue; int id = cellOf(d); if (id >= 0 && id != 13 && !cell[id]) { cell[id] = true; ++k; } }
  return k;
}
// Fit offset + diagonal+off-diagonal correction from the point cloud. Returns false if the cloud is too small or too flat.
inline bool fit(const V *p, int n, Cal &out) {
  if (n < 60) return false;
  // 1. offset: refine the centre so that the distance of every point from it is as equal as possible (gradient steps on the variance of the radius)
  V c = {0, 0, 0}; for (int i = 0; i < n; ++i) c = c + p[i]; c = c * (1.0f / n);
  for (int it = 0; it < 120; ++it) {
    float rm = 0; for (int i = 0; i < n; ++i) rm += len(p[i] - c); rm /= n;
    V g = {0, 0, 0}; for (int i = 0; i < n; ++i) { V d = p[i] - c; float r = len(d); if (r < 1e-6f) continue; g = g + d * ((r - rm) / r); }
    c = c + g * (1.0f / n);
  }
  // 2. soft iron: covariance of the centred points; its inverse square root maps the ellipsoid to a sphere (Jacobi eigen decomposition of a 3x3 symmetric matrix)
  double C[3][3] = {{0, 0, 0}, {0, 0, 0}, {0, 0, 0}};
  for (int i = 0; i < n; ++i) { V d = p[i] - c; double v[3] = {d.x, d.y, d.z}; for (int a = 0; a < 3; ++a) for (int b = 0; b < 3; ++b) C[a][b] += v[a] * v[b]; }
  for (int a = 0; a < 3; ++a) for (int b = 0; b < 3; ++b) C[a][b] /= n;
  double E[3][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
  for (int sweep = 0; sweep < 40; ++sweep) {
    int pi = 0, qi = 1; double big = fabs(C[0][1]); if (fabs(C[0][2]) > big) { big = fabs(C[0][2]); pi = 0; qi = 2; } if (fabs(C[1][2]) > big) { big = fabs(C[1][2]); pi = 1; qi = 2; }
    if (big < 1e-12) break;
    double th = 0.5 * atan2(2 * C[pi][qi], C[qi][qi] - C[pi][pi]), cs = cos(th), sn = sin(th);
    for (int k = 0; k < 3; ++k) { double a = C[k][pi], b = C[k][qi]; C[k][pi] = cs * a - sn * b; C[k][qi] = sn * a + cs * b; }
    for (int k = 0; k < 3; ++k) { double a = C[pi][k], b = C[qi][k]; C[pi][k] = cs * a - sn * b; C[qi][k] = sn * a + cs * b; }
    for (int k = 0; k < 3; ++k) { double a = E[k][pi], b = E[k][qi]; E[k][pi] = cs * a - sn * b; E[k][qi] = sn * a + cs * b; }
  }
  double lam[3] = {C[0][0], C[1][1], C[2][2]}; if (lam[0] <= 0 || lam[1] <= 0 || lam[2] <= 0) return false;
  double lmax = fmax(lam[0], fmax(lam[1], lam[2])), lmin = fmin(lam[0], fmin(lam[1], lam[2])); if (lmin < lmax * 0.02) return false;   // the cloud is nearly flat: the board was not turned in all directions
  // A = E * diag(1/sqrt(lam)) * E^T  scaled so that the mean radius becomes 1, then multiplied by the mean field strength
  double Ainv[3][3]; for (int a = 0; a < 3; ++a) for (int b = 0; b < 3; ++b) { double s = 0; for (int k = 0; k < 3; ++k) s += E[a][k] * (1.0 / sqrt(lam[k])) * E[b][k]; Ainv[a][b] = s; }
  // mean radius after the map
  double rs = 0; for (int i = 0; i < n; ++i) { V d = p[i] - c; double v[3] = {d.x, d.y, d.z}, w[3]; for (int a = 0; a < 3; ++a) w[a] = Ainv[a][0] * v[0] + Ainv[a][1] * v[1] + Ainv[a][2] * v[2]; rs += sqrt(w[0] * w[0] + w[1] * w[1] + w[2] * w[2]); } rs /= n;
  // field strength: the mean raw distance from the centre, geometric mean of the axes (keeps the unit of the sensor)
  double strength = pow(lam[0] * lam[1] * lam[2], 1.0 / 6.0) * sqrt(3.0);
  double k = strength / rs; for (int a = 0; a < 3; ++a) for (int b = 0; b < 3; ++b) out.A.m[a][b] = (float)(Ainv[a][b] * k);
  out.offset = c; out.radius = (float)strength; out.samples = n; out.valid = true;
  // quality: spread of the radius after the correction (0 = a perfect sphere) and how much of the sphere the samples cover
  double m1 = 0, m2 = 0; int hit[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  for (int i = 0; i < n; ++i) { V v = calibrate(out, p[i]); double r = len(v); m1 += r; m2 += r * r; int o = (v.x > 0) | ((v.y > 0) << 1) | ((v.z > 0) << 2); hit[o] = 1; }
  m1 /= n; m2 /= n; out.roundness = (float)(sqrt(fmax(0, m2 - m1 * m1)) / m1); int cnt = 0; for (int i = 0; i < 8; ++i) cnt += hit[i]; out.coverage = cnt / 8.0f;
  for (int i = 0; i < n; ++i) { V v = calibrate(out, p[i]); int o = (v.x > 0) | ((v.y > 0) << 1) | ((v.z > 0) << 2); out.octR[o] += len(v); ++out.octN[o]; }
  for (int o = 0; o < 8; ++o) if (out.octN[o]) out.octR[o] /= out.octN[o];   // mean radius per octant: a magnet in one direction shows up as one octant differing from the rest
  return true;
}
// ---- Least-squares ellipsoid fit (the real thing). Solves  (x-c)'M(x-c) = const  for all 9 shape/centre numbers at once by the normal equations, so it does NOT depend on how evenly the board was turned.
// The iterative fit above (centre by gradient steps, covariance for the shape) reads 10-18 % round on a hand-turned, PERFECTLY rigid module because uneven coverage biases it; this one reads <1 %.
// The data is centred on its mean first (the offset is often bigger than the field radius, and the "= 1" form needs the origin inside the ellipsoid) and scaled by 1/40 uT for conditioning.
inline bool fitLS(const V *p, int n, Cal &out) {
  if (n < 40) return false;
  V mean = {0, 0, 0}; for (int i = 0; i < n; ++i) mean = mean + p[i]; mean = mean * (1.0f / n);
  const double sc = 1.0 / 40; double N[9][10] = {};
  for (int i = 0; i < n; ++i) { double x = (p[i].x - mean.x) * sc, y = (p[i].y - mean.y) * sc, z = (p[i].z - mean.z) * sc, r[9] = {x * x, y * y, z * z, 2 * x * y, 2 * x * z, 2 * y * z, 2 * x, 2 * y, 2 * z};
    for (int a = 0; a < 9; ++a) { for (int b = 0; b < 9; ++b) N[a][b] += r[a] * r[b]; N[a][9] += r[a]; } }
  double v[9];   // Gauss-Jordan with partial pivoting on the 9x9 normal equations
  for (int c = 0; c < 9; ++c) { int q = c; for (int r = c + 1; r < 9; ++r) if (fabs(N[r][c]) > fabs(N[q][c])) q = r; if (fabs(N[q][c]) < 1e-12) return false;
    for (int k = 0; k < 10; ++k) { double t = N[c][k]; N[c][k] = N[q][k]; N[q][k] = t; }
    for (int r = 0; r < 9; ++r) if (r != c) { double f = N[r][c] / N[c][c]; for (int k = c; k < 10; ++k) N[r][k] -= f * N[c][k]; } }
  for (int i = 0; i < 9; ++i) v[i] = N[i][9] / N[i][i];
  double M[3][3] = {{v[0], v[3], v[4]}, {v[3], v[1], v[5]}, {v[4], v[5], v[2]}}, g[3] = {v[6], v[7], v[8]}, S[3][3], E[3][3] = {{1, 0, 0}, {0, 1, 0}, {0, 0, 1}};
  for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j) S[i][j] = M[i][j];
  for (int sweep = 0; sweep < 60; ++sweep) {   // Jacobi eigen decomposition of the symmetric 3x3
    int pi = 0, qi = 1; double big = fabs(S[0][1]); if (fabs(S[0][2]) > big) { big = fabs(S[0][2]); pi = 0; qi = 2; } if (fabs(S[1][2]) > big) { big = fabs(S[1][2]); pi = 1; qi = 2; } if (big < 1e-14) break;
    double th = 0.5 * atan2(2 * S[pi][qi], S[qi][qi] - S[pi][pi]), cs = cos(th), sn = sin(th);
    for (int k = 0; k < 3; ++k) { double a = S[k][pi], b = S[k][qi]; S[k][pi] = cs * a - sn * b; S[k][qi] = sn * a + cs * b; }
    for (int k = 0; k < 3; ++k) { double a = S[pi][k], b = S[qi][k]; S[pi][k] = cs * a - sn * b; S[qi][k] = sn * a + cs * b; }
    for (int k = 0; k < 3; ++k) { double a = E[k][pi], b = E[k][qi]; E[k][pi] = cs * a - sn * b; E[k][qi] = sn * a + cs * b; } }
  double lam[3] = {S[0][0], S[1][1], S[2][2]}; if (lam[0] <= 0 || lam[1] <= 0 || lam[2] <= 0) return false;   // not an ellipsoid
  double lmax = fmax(lam[0], fmax(lam[1], lam[2])), lmin = fmin(lam[0], fmin(lam[1], lam[2])); if (lmin < lmax * 0.01) return false;   // nearly flat
  double Mi[3][3]; for (int i = 0; i < 3; ++i) for (int j = 0; j < 3; ++j) { double s = 0; for (int k = 0; k < 3; ++k) s += E[i][k] * E[j][k] / lam[k]; Mi[i][j] = s; }
  double c[3]; for (int i = 0; i < 3; ++i) c[i] = -(Mi[i][0] * g[0] + Mi[i][1] * g[1] + Mi[i][2] * g[2]);
  double kk = 1 + (c[0] * (M[0][0] * c[0] + M[0][1] * c[1] + M[0][2] * c[2]) + c[1] * (M[1][0] * c[0] + M[1][1] * c[1] + M[1][2] * c[2]) + c[2] * (M[2][0] * c[0] + M[2][1] * c[1] + M[2][2] * c[2])); if (kk <= 0) return false;
  double semi = 1; for (int k = 0; k < 3; ++k) semi *= sqrt(kk / lam[k]); semi = cbrt(semi); const double R = semi * 40.0;   // geometric mean of the semi-axes, back in uT
  for (int a = 0; a < 3; ++a) for (int b = 0; b < 3; ++b) { double s = 0; for (int k = 0; k < 3; ++k) s += E[a][k] * sqrt(lam[k] / kk) * E[b][k]; out.A.m[a][b] = (float)(s * R / 40.0); }   // maps the ellipsoid to a sphere of radius R
  out.offset = {mean.x + (float)(c[0] / sc), mean.y + (float)(c[1] / sc), mean.z + (float)(c[2] / sc)}; out.radius = (float)R; out.samples = n; out.valid = true;
  double m1 = 0, m2 = 0; int hit[8] = {0, 0, 0, 0, 0, 0, 0, 0};
  for (int i = 0; i < n; ++i) { V w = calibrate(out, p[i]); double r = len(w); m1 += r; m2 += r * r; hit[(w.x > 0) | ((w.y > 0) << 1) | ((w.z > 0) << 2)] = 1; }
  m1 /= n; m2 /= n; out.roundness = (float)(sqrt(fmax(0, m2 - m1 * m1)) / m1); int cnt = 0; for (int i = 0; i < 8; ++i) cnt += hit[i]; out.coverage = cnt / 8.0f; out.roundTrim = out.roundness;
  for (int i = 0; i < n; ++i) { V w = calibrate(out, p[i]); int o = (w.x > 0) | ((w.y > 0) << 1) | ((w.z > 0) << 2); out.octR[o] += len(w); ++out.octN[o]; } for (int o = 0; o < 8; ++o) if (out.octN[o]) out.octR[o] /= out.octN[o];
  return true;
}
// Robust version: fit, throw away the 15% of points whose radius is furthest from the mean, fit again on the rest. roundness is then measured over ALL points with the second fit
// (so it is honest), roundTrim over the kept points only (what the calibration actually explains). If roundTrim is good and roundness is poor, a few bad samples are the problem;
// if both are poor, the field really is not constant when the board turns (a magnet or current moving relative to the sensor).
inline bool fitRobust(const V *p, int n, Cal &out) {
  Cal first; if (!fit(p, n, first)) return false;
  static float dev[MAXS]; static V keep[MAXS]; float mean = 0; for (int i = 0; i < n; ++i) { dev[i] = len(calibrate(first, p[i])); mean += dev[i]; } mean /= n;
  float d2[MAXS]; for (int i = 0; i < n; ++i) d2[i] = fabsf(dev[i] - mean);
  float sorted[MAXS]; for (int i = 0; i < n; ++i) sorted[i] = d2[i]; for (int i = 1; i < n; ++i) { float v = sorted[i]; int j = i - 1; while (j >= 0 && sorted[j] > v) { sorted[j + 1] = sorted[j]; --j; } sorted[j + 1] = v; }
  float cut = sorted[(int)(n * 0.85f)]; int m = 0; for (int i = 0; i < n; ++i) if (d2[i] <= cut) keep[m++] = p[i];
  Cal second; if (m < 60 || !fit(keep, m, second)) { out = first; return true; }
  // roundness of the second calibration over all points, and over the kept ones
  double a1 = 0, a2 = 0; for (int i = 0; i < n; ++i) { double r = len(calibrate(second, p[i])); a1 += r; a2 += r * r; } a1 /= n; a2 /= n; second.roundTrim = second.roundness; second.roundness = (float)(sqrt(fmax(0, a2 - a1 * a1)) / a1);
  second.dropped = n - m; second.samples = n;
  out = (second.roundness < first.roundness * 0.9f) ? second : first;   // keep the plain fit unless trimming clearly helps; trimming clean data only makes it worse
  out.roundTrim = second.roundTrim; out.dropped = (out.roundness == second.roundness) ? second.dropped : 0; out.samples = n; return true;
}
// ---- heading: the horizontal field direction after removing the board's tilt ----
// roll / pitch in radians with the project's convention (positive pitch = nose down, positive roll = banks right); body x forward, y left, z up.
// The result is the angle of the board's forward axis measured from magnetic north (counter-clockwise positive, like the yaw in Flight.h).
inline float heading(V field, float roll, float pitch) {
  // rotate the field from the board frame to the level frame: undo roll about x, then pitch about y
  float cr = cosf(roll), sr = sinf(roll), cp = cosf(pitch), sp = sinf(pitch);
  float y1 = field.y * cr - field.z * sr, z1 = field.y * sr + field.z * cr;           // undo roll
  float x2 = field.x * cp + z1 * sp, y2 = y1;                                          // undo pitch (nose down positive)
  (void)z1; return atan2f(y2, x2);                                                     // angle of the horizontal field in the board's level frame
}
inline float wrapPi(float a) { while (a > 3.14159265f) a -= 6.2831853f; while (a < -3.14159265f) a += 6.2831853f; return a; }
// Slow complementary pull of the gyro yaw towards a compass-derived yaw. The compass gives an ABSOLUTE heading, the game wants a heading relative to the moment the player
// pressed "centre": so the fusion works on the DIFFERENCE gyro - compass and only removes its slow drift.
// Sign: heading() returns the angle of north as seen in the board's level frame. When the board turns by +a (counter-clockwise, the same positive direction as the game's yaw) north appears to
// move by -a, so heading = N0 - true and `sign` is +1. If the module is mounted mirrored, or the axes are swapped, the sign comes out -1: measure it once with the axis test (CompassBus.h)
// and store it. Maths: gyroYaw = true + drift(t); sign*heading = N0 - true. So d = gyroYaw + sign*heading = drift(t) + N0.
// N0 is constant, drift moves slowly. A slow filter `lag` of d follows the drift; `base` is d at the moment the yaw was (re)centred. Corrected yaw = gyroYaw - (lag - base):
// it equals the true yaw plus the constant drift0, i.e. it is relative to the centring moment exactly as before, but no longer wanders.
// A first-order filter lags a steady drift by tau * rate (10 s * 0.02 rad/s = 0.2 rad = 11 degrees). So the filter also tracks the drift RATE (a second, slower pass over the
// filtered value) and adds rate * tau back: a type-2 tracker with no lag for a constant drift. The rate estimate is clamped to what a real gyro bias can be (0.1 rad/s) and only
// moves when the samples are accepted, so a disturbance cannot invent a fast drift.
struct Fusion {
  float lag = 0, base = 0, rate = 0, prevLag = 0; bool have = false; float tau = 6.0f, rateTau = 25.0f, gate = 0.25f, sign = 1.0f; int accepted = 0, rejected = 0; float sinceRate = 0;
  // hold: the board is tipped too far for the compass (or the gyro yaw) to mean anything. The output yaw is frozen at its last value; on the first good sample after the hold the filter
  // snaps to the compass (relative to the recentre reference `base`) and follows it quickly for `boost` seconds, so the yaw comes back at once instead of creeping back over ~15 s.
  bool hold = false, lost = false; float out = 0, boost = 0;
  void recenter() { have = false; rate = 0; }  // call when the game recentres the yaw (the gyro yaw is reset to 0 there)
  float update(float gyroYaw, float compassHeading, float strength, bool speakerBusy, float yawRate, float dt) {
    if (hold) { lost = true; if (!have) return gyroYaw; return out; }
    float d = wrapPi(gyroYaw + sign * compassHeading);
    bool good = fabsf(strength - 1.0f) < gate && !speakerBusy && fabsf(yawRate) < 1.2f;   // ignore a sample when the field strength is off, the speaker plays, or the board turns fast
    if (!have) { if (good) { lag = base = prevLag = d; have = true; sinceRate = 0; lost = false; } return out = gyroYaw; }
    if (good && lost) { lag = prevLag = d; sinceRate = 0; boost = 1.5f; lost = false; }   // back from a hold: take the compass at once
    if (good) {
      float tk = boost > 0 ? 0.4f : tau; boost -= dt;
      lag += wrapPi(d - lag) * (1 - expf(-dt / tk)); ++accepted;
      sinceRate += dt; if (sinceRate >= 1.0f) { float r = wrapPi(lag - prevLag) / sinceRate; rate += (r - rate) * (1 - expf(-sinceRate / rateTau)); if (rate > 0.1f) rate = 0.1f; if (rate < -0.1f) rate = -0.1f; prevLag = lag; sinceRate = 0; }
    } else ++rejected;
    float est = lag + rate * tau;              // the filter lags by rate*tau: add it back
    return out = wrapPi(gyroYaw - wrapPi(est - base));
  }
};
}  // namespace mag
