// The 24 LEDs are a closed channel of liquid light. It leans towards the other heart, splashes when they touch,
// and the two colours swirl into each other only while glued. Port of simulation/efeito.js.
#pragma once
#include <math.h>
#include "geometry.h"

struct FluidInput { float light; bool connected, glued; float stretch, showcase; };

class Fluid {
 public:
  float level[LEDS] = {};    // brightness 0..1, where 1 = the LED cap
  float mixed[LEDS] = {};    // how far the other colour has soaked in
  float other[LEDS] = {};    // share of the other colour shown now

  explicit Fluid(int side) { setSide(side); }
  void setSide(int s) {      // +1: the other heart is on the right, seen from the front
    side = s;
    for (int i = 0; i < LEDS; i++) contact[i] = expf((SLOT_X[i] * s - 25.6f) / 13);
  }

  void step(float dt, const FluidInput& e, float breath) {
    constexpr float W = 2 * (float)M_PI / LEDS, G = 60, FRICTION = 1.5f;
    constexpr int SUB = 2;
    t += dt;
    if (e.glued != glued) kick(e.glued ? 7 : -16);           // splash when they join, recoil when they let go
    glued = e.glued;
    const float k = 1 - expf(-dt * 7), d = dt / SUB, swirl = .10f + .10f * e.light;
    stretch += ((e.glued ? e.stretch : 0) - stretch) * k;
    const float wantPull = e.glued ? .3f + stretch : e.connected ? .42f : 1.2f * e.light;
    const float wantMean = fmaxf(e.glued ? .92f - .6f * stretch : e.connected ? .42f : .15f + .25f * e.light, .6f * e.showcase);
    pull += (wantPull - pull) * k;
    mean += (wantMean - mean) * k;

    float phi[LEDS];
    for (int i = 0; i < LEDS; i++)
      phi[i] = -pull * contact[i] + swirl * (sinf(2 * W * i - .9f * t) + .7f * sinf(3 * W * i + 1.4f * t));
    for (int s = 0; s < SUB; s++) {                          // shallow water on a ring
      for (int i = 0; i < LEDS; i++) { const int j = (i + 1) % LEDS; v[i] += d * (-G * (h[j] - h[i] + .8f * (phi[j] - phi[i])) - FRICTION * v[i]); }
      for (int i = 0; i < LEDS; i++) h[i] += d * (v[(i + LEDS - 1) % LEDS] - v[i]);
    }

    float next[LEDS];
    for (int i = 0; i < LEDS; i++) {
      const float q = mixed[i], lap = mixed[(i + LEDS - 1) % LEDS] + mixed[(i + 1) % LEDS] - 2 * q, a = contact[i];
      const float flow = e.glued ? 14 * a * a * (1 - q) - (.02f + 1.5f * stretch * (1 - a)) * q : -3 * q;
      next[i] = clamp(q + dt * (18 * lap + flow), 0, 1);
      other[i] = next[i] * (.5f + .36f * sinf(2 * W * i - side * 1.7f * t) + .14f * sinf(3 * W * i + side * 1.1f * t));
    }
    const float amp = e.glued ? .12f : e.connected ? .35f : .5f, b = mean * (1 - amp + amp * breath);
    for (int i = 0; i < LEDS; i++) { mixed[i] = next[i]; level[i] = clamp(b + h[i] * fminf(1.1f, .55f + mean), .02f, 1); }
  }

 private:
  float h[LEDS] = {}, v[LEDS] = {}, contact[LEDS], t = 0, pull = 0, mean = .16f, stretch = 0;
  int side = 1;
  bool glued = false;
  void kick(float k) { for (int i = 0; i < LEDS; i++) v[i] += k * (contact[(i + 1) % LEDS] - contact[i]); }
  static float clamp(float x, float a, float b) { return x < a ? a : x > b ? b : x; }
};
