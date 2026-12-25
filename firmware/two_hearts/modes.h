// Six light modes for each heart. A mode is a pure function of LED index, time and position. Port of simulation/modos.js.
#pragma once
#include <math.h>
#include <stdint.h>
#include "geometry.h"
#include "fluid.h"

struct Rgb { float r, g, b; };                 // sRGB, 0..255
struct Glow { Rgb color; float gain; };
constexpr int MODES = 6;
constexpr float SHOWCASE_S = 6, SAVE_AFTER_S = 5;
constexpr const char* MODE_NAMES[2][MODES] = {{"Pink", "Cherry", "Sunset", "Petals", "Cotton candy", "Ribbon"}, {"Blue", "Sea", "Aurora", "Stars", "Rain", "Ice"}};

inline Rgb blend(const Rgb& a, const Rgb& b, float k) {   // in linear light, as the LEDs do
  k = k < 0 ? 0 : k > 1 ? 1 : k;
  auto c = [k](float x, float y) { const float p = powf(x, 2.2f); return powf(p + (powf(y, 2.2f) - p) * k, 1 / 2.2f); };
  return {c(a.r, b.r), c(a.g, b.g), c(a.b, b.b)};
}
namespace wave {
constexpr float TURN = 2 * (float)M_PI / LEDS;
inline float hash(int i) { return (uint32_t(i) * 2654435761u) / 4294967296.f; }
inline float osc(float v) { return .5f + .5f * sinf(v); }
inline float bell(float v, float w) { return expf(-(v / w) * (v / w)); }
inline float frac(float v) { return v - floorf(v); }
inline float twinkle(int i, float t) { const float v = frac(t / (2.6f + 2.2f * hash(i + 1)) + hash(i + 77)); if (v >= .4f) return 0; const float s = sinf((float)M_PI * v / .4f); return s * s; }
inline Rgb blend3(const Rgb& a, const Rgb& b, const Rgb& c, float k) { return k < 1 ? blend(a, b, k) : blend(b, c, k - 1); }
}

inline Glow modeGlow(int heart, int mode, int i, float t, float x, float y) {
  using namespace wave;
  float p, k;
  switch (heart * MODES + mode) {
    default: return {{255, 63, 174}, 1};
    case 1: { const float v = frac(t * 1.05f); p = bell(v - .15f, .07f) + .7f * bell(v - .4f, .08f); return {blend({212, 20, 60}, {255, 90, 150}, p), .45f + 1.05f * p}; }
    case 2: k = 2 * osc(TURN * i - .7f * t); return {blend3({255, 122, 46}, {255, 63, 110}, {224, 70, 200}, k), .85f + .3f * osc(2 * TURN * i + .9f * t)};
    case 3: p = twinkle(i, t); return {blend({255, 63, 150}, {255, 196, 220}, p), .45f + 1.15f * p};
    case 4: k = osc(x * .09f + 1.1f * t); return {blend({255, 95, 184}, {240, 160, 234}, k), .8f + .35f * k};
    case 5: p = expf(-LEDS * frac((7 * t - i) / LEDS) / 4.5f); return {blend({200, 32, 126}, {255, 106, 210}, 1.3f * p), .45f + 1.5f * p};
    case 6: return {{44, 116, 255}, 1};
    case 7: k = osc(.17f * y - 1.9f * t); return {blend({21, 70, 255}, {25, 200, 230}, k), .55f + .75f * k};
    case 8: k = osc(TURN * i + .5f * t) + osc(2 * TURN * i - .8f * t); return {blend3({34, 227, 154}, {42, 123, 255}, {138, 77, 255}, k), .75f + .4f * osc(3 * TURN * i + t)};
    case 9: p = twinkle(i + 40, t); return {blend({26, 44, 255}, {207, 228, 255}, p), .35f + 1.3f * p};
    case 10: { const float a = y - (56 - 66 * frac(t / 1.7f + (x < 0 ? .5f : 0))); p = a > 0 ? expf(-a / 11) : expf(a / 3); return {blend({11, 77, 255}, {95, 200, 255}, p), .35f + 1.25f * p}; }
    case 11: p = bell((x + .6f * y - 8) - (110 * frac(t / 3.2f) - 55), 13); return {blend({60, 150, 255}, {180, 236, 255}, p), .6f + .95f * p};
  }
}

class ModePlayer {
 public:
  int heart, mode, previous;
  float since = -99;
  ModePlayer(int h, int m) : heart(h), mode(m), previous(m) {}
  void choose(int m, float t) { if (m == mode) return; previous = mode; mode = m; since = t; }
  void next(float t) { choose((mode + 1) % MODES, t); }
  bool breathes() const { return mode == 0; }
  float showcase(float t) const { const float v = (SHOWCASE_S + 1.5f - (t - since)) / 1.5f; return v < 0 ? 0 : v > 1 ? 1 : v; }
  Glow glow(int i, float t, float animation) const {         // a new mode pours from the top to the tip in 0.7 s
    const float x = LED_X[i], y = LED_Y[i], k = ((t - since) / .7f * 62 - (54 - y)) / 8;
    const Glow a = modeGlow(heart, mode, i, animation, x, y);
    if (k >= 1) return a;
    const Glow b = modeGlow(heart, previous, i, animation, x, y);
    const float q = k < 0 ? 0 : k;
    return {blend(b.color, a.color, q), b.gain + (a.gain - b.gain) * q};
  }
};

// final light of one LED: fluid level x mode, plus the colour of the other heart where they are mixed
inline Glow paint(const Fluid& f, const ModePlayer& me, const ModePlayer& you, int i, float t, float animation) {
  const Glow a = me.glow(i, t, animation);
  const float gain = f.level[i] * (1 + (a.gain - 1) * (1 - .8f * f.mixed[i]));
  return {f.other[i] > .004f ? blend(a.color, you.glow(i, t, animation).color, f.other[i]) : a.color, gain > 1 ? 1 : gain};
}
