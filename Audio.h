#pragma once
// Drone sound synthesis. Pure C++ (no Arduino deps) so tests/audio_test.cpp can analyse the output on a PC.
// The same model is mirrored in the browser (GamePage.h) so both outputs sound alike: constants live in one table here.
#include <math.h>
#include <stdint.h>
namespace au {
constexpr float PI_F = 3.14159265f;
struct Mix { float throttle = 0, thrust = 0, speed = 0, turn = 0, roll = 0, pitch = 0, yawRate = 0, hit = 0; bool crashed = false; };
// Firework voices: up to 4 at once. A burst is a short thump (low sine falling 140 -> 45 Hz) + a noise crack that fades in ~0.9 s, then a crackle tail of random pops.
struct Bang { float env = 0, ph = 0, f = 0, lp = 0, tail = 0; };
// Tone map. Rotor blade-pass frequency rises with thrust; tuned for a small quad.
constexpr float F_IDLE = 85, F_FULL = 330;        // fundamental of the motor tone, Hz
constexpr float WIND_SPEED_FULL = 14;             // m/s at which wind noise is at full level
inline float clampf(float v, float a, float b) { return v < a ? a : v > b ? b : v; }

struct Synth {
  uint32_t rate = 22050;
  float ph[4] = {0, 0.13f, 0.37f, 0.71f};         // four motors, slightly detuned so they beat like real ones
  float det[4] = {1.000f, 1.013f, 0.991f, 1.026f};
  float noise = 0, lp1 = 0, lp2 = 0, wind = 0, whoosh = 0, crashEnv = 0, crashLp = 0, fEnv = 0, gain = 0;
  uint32_t rng = 22222; bool wasCrashed = false;
  Bang bang[4]; volatile float bangReq[4] = {0, 0, 0, 0};   // bangReq: set by the network task (level 0..1), taken here
  float rnd() { rng = rng * 1664525u + 1013904223u; return ((rng >> 9) / 4194304.0f) - 1.0f; }
  // ctrl-rate smoothing of the inputs: sound never jumps even if the data does
  float tf = F_IDLE, amp = 0, windAmp = 0, whooshAmp = 0;
  void render(const Mix &m, float volume, int16_t *out, int n) {
    float tgtF = F_IDLE + (F_FULL - F_IDLE) * clampf(m.thrust, 0, 1);
    float tgtAmp = m.throttle < 0.02f && m.thrust < 0.02f ? 0 : 0.30f + 0.55f * clampf(m.thrust, 0, 1);
    float tgtWind = clampf(m.speed / WIND_SPEED_FULL, 0, 1);
    float tgtWhoosh = clampf(fabsf(m.turn) * 0.9f + fabsf(m.yawRate) * 0.35f, 0, 1);
    if (m.crashed && !wasCrashed) crashEnv = 1.0f;
    wasCrashed = m.crashed;
    for (int b = 0; b < 4; ++b) if (bangReq[b] > 0) { Bang &q = bang[b]; q.env = bangReq[b]; q.f = 140; q.tail = bangReq[b]; q.ph = 0; bangReq[b] = 0; }
    float aF = 1 - expf(-(float)n / rate / 0.09f), aA = 1 - expf(-(float)n / rate / 0.12f), aW = 1 - expf(-(float)n / rate / 0.25f);
    tf += (tgtF - tf) * aF; amp += (tgtAmp * (m.crashed ? 0 : 1) - amp) * aA; windAmp += (tgtWind - windAmp) * aW; whooshAmp += (tgtWhoosh - whooshAmp) * aW;
    constexpr float MAX_LEVEL = 0.50f;                   // 100% in the menu = 50% of the earlier full level
    float dt = 1.0f / rate, vol = volume * volume * MAX_LEVEL;   // squared: perceived loudness is roughly logarithmic
    for (int i = 0; i < n; ++i) {
      float s = 0;
      for (int k = 0; k < 4; ++k) {
        ph[k] += tf * det[k] * dt; ph[k] -= floorf(ph[k]);
        float a = ph[k] * 2 * PI_F;
        // harmonics give the buzzy motor timbre; higher thrust adds upper harmonics
        s += sinf(a) + 0.55f * sinf(2 * a + 0.4f) + (0.25f + 0.35f * clampf(m.thrust, 0, 1)) * sinf(3 * a + 1.1f) + 0.12f * sinf(5 * a);
      }
      s *= 0.25f * 0.45f * amp;
      float nz = rnd();
      lp1 += (nz - lp1) * 0.18f; lp2 += (lp1 - lp2) * 0.18f;                      // band-limited noise
      float prop = (nz - lp1) * 0.10f * amp * (0.4f + clampf(m.thrust, 0, 1));    // prop hiss
      float wnd = lp2 * 1.6f * windAmp * windAmp * (0.3f + 0.7f * windAmp);       // wind rush
      float whs = (lp1 - lp2) * 2.2f * whooshAmp;                                  // turning swish
      crashLp += (nz - crashLp) * 0.5f;
      float crash = crashEnv > 0.001f ? (crashLp * 0.9f + sinf(crashEnv * 40.0f) * 0.25f) * crashEnv : 0;
      crashEnv *= 1 - 3.5f * dt;
      float bg = 0;
      for (int b = 0; b < 4; ++b) {
        Bang &q = bang[b];
        if (q.env > 0.0005f) {
          q.f += (45.0f - q.f) * 3.0f * dt; q.ph += q.f * dt; q.ph -= floorf(q.ph);
          q.lp += (nz - q.lp) * 0.35f;
          bg += (sinf(q.ph * 2 * PI_F) * 0.9f + (nz - q.lp) * 0.8f * q.env + q.lp * 0.5f * q.env) * q.env;
          q.env *= 1 - 3.2f * dt;
          q.tail *= 1 - 1.6f * dt;
          if (q.tail > 0.02f && ((rnd() + 1) * 0.5f) > 0.9985f) q.env = fmaxf(q.env, q.tail * 0.45f);   // crackle: random small pops while the tail lasts
        }
      }
      float x = (s + prop + wnd + whs + crash + bg * 0.55f) * vol;
      x = x / (1 + fabsf(x));                                                      // soft limiter: never clips harshly
      out[i] = (int16_t)(x * 26000.0f);
    }
  }
};
}  // namespace au
