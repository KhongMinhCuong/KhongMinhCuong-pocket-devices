#pragma once
// Drone sound synthesis. Pure C++ (no Arduino deps) so tests/audio_test.cpp can analyse the output on a PC.
// The same model is mirrored in the browser (GamePage.h) so both outputs sound alike: constants live in one table here.
#include <math.h>
#include <stdint.h>
namespace au {
constexpr float PI_F = 3.14159265f;
struct Mix { float throttle = 0, thrust = 0, speed = 0, turn = 0, roll = 0, pitch = 0, yawRate = 0, hit = 0; bool crashed = false; };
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
      float x = (s + prop + wnd + whs + crash) * vol;
      x = x / (1 + fabsf(x));                                                      // soft limiter: never clips harshly
      out[i] = (int16_t)(x * 26000.0f);
    }
  }
};
}  // namespace au
