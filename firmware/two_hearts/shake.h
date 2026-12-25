// Tells a shake on purpose from a backpack that is moving: be still, shake, stop, shake, stop. Port of simulation/sacudida.js.
#pragma once

struct ShakeSetting { float still, gap, length; int contacts, times; float pauseMin, pauseMax, end; };
constexpr ShakeSetting SHAKE_HIGH     = {.8f, .32f, .6f, 5, 1, 0, 0, 0};
constexpr ShakeSetting SHAKE_MEDIUM   = {1.5f, .30f, 1.0f, 8, 1, 0, 0, 0};
constexpr ShakeSetting SHAKE_LOW      = {2.0f, .28f, 1.5f, 12, 1, 0, 0, 0};
constexpr ShakeSetting SHAKE_BACKPACK = {1.5f, .30f, .6f, 6, 2, .4f, 1.4f, .5f};

class Shake {
 public:
  explicit Shake(ShakeSetting s = SHAKE_BACKPACK) : a(s) {}
  void contact(float t) {                        // every time the spring touches
    const float p = t - last;
    if (p < .004f) return;                       // bounce
    if (p > a.still) { valid = true; start = t; n = 1; done = 0; }
    else if (p > a.gap) {
      if (good() && done + 1 < a.times && p >= a.pauseMin && p <= a.pauseMax) { done++; start = t; n = 1; }
      else valid = false;                        // stopped at the wrong time: be still again first
    } else n++;
    last = t;
  }
  bool step(float t) {                           // true once per recognised shake
    if (good() && done + 1 >= a.times && t - last >= a.end) { valid = false; return true; }
    return false;
  }
 private:
  ShakeSetting a;
  float last = -99, start = 0;
  int n = 0, done = 0;
  bool valid = false;
  bool good() const { return valid && last - start >= a.length && n >= a.contacts; }
};
