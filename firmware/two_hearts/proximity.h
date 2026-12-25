// RSSI of each packet from the other heart -> how much light, connected, glued.
// Port of simulation/logica.js; test/ checks that both give the same answer.
#pragma once
#include <math.h>
#include <algorithm>

struct Proximity {
  // dB relative to the 1 m calibration, and seconds a level must hold
  static constexpr float CONNECT = -4, CONNECT_S = .3f, RELEASE = -15, RELEASE_S = 3;
  static constexpr float GLUE = 8, GLUE_S = .2f, UNGLUE = 3, UNGLUE_S = .3f;
  static constexpr float LIGHT_0 = -18, LIGHT_1 = -4, LOST_S = 3, SMOOTH_S = .35f, LIGHT_S = .8f;
  static constexpr int MEDIAN = 5;

  float calibration;
  bool connected = false, glued = false;
  float light = 0;

  explicit Proximity(float rssiAt1m) : calibration(rssiAt1m) {}

  void packet(float t, float rssi) {
    const float dt = t - lastPacket;
    if (dt > LOST_S) { count = 0; valid = false; }
    if (count == MEDIAN) { for (int i = 1; i < MEDIAN; i++) window[i - 1] = window[i]; count--; }
    window[count++] = rssi;
    float s[MEDIAN];
    for (int i = 0; i < count; i++) { int j = i; for (; j > 0 && s[j - 1] > window[i]; j--) s[j] = s[j - 1]; s[j] = window[i]; }   // insertion sort
    const float median = s[count / 2];                       // throws single spikes away
    level = valid ? level + (median - level) * (1 - expf(-std::min(dt, 1.f) / SMOOTH_S)) : median;
    valid = true;
    lastPacket = t;
  }

  bool hears() const { return valid && now - lastPacket < LOST_S; }
  float relative() const { return hears() ? level - calibration : -99; }

  void step(float t) {
    const float dt = t - now;
    now = t;
    const float r = relative();
    if (!connected) {
      if (hold(r > CONNECT && count >= MEDIAN, tConnect, CONNECT_S)) { connected = true; tRelease = -1; }
    } else if (hold(r < RELEASE, tRelease, RELEASE_S)) { connected = false; tConnect = -1; }
    if (hold(glued ? r < UNGLUE : connected && r > GLUE, tGlue, glued ? UNGLUE_S : GLUE_S)) { glued = !glued; tGlue = -1; }
    if (!connected) glued = false;
    const float target = connected ? 1 : .6f * clamp01((r - LIGHT_0) / (LIGHT_1 - LIGHT_0));
    light += (target - light) * (1 - expf(-dt / LIGHT_S));
  }

  float stretch() const { return glued ? clamp01((GLUE - relative()) / (GLUE - UNGLUE)) : 0; }   // 0 = pressed together, 1 = about to let go
  float packetInterval() const { return connected ? .05f : hears() ? .1f : .5f; }

 private:
  float window[MEDIAN] = {}, level = 0, lastPacket = -1e9f, now = 0, tConnect = -1, tRelease = -1, tGlue = -1;
  int count = 0;
  bool valid = false;
  static float clamp01(float v) { return v < 0 ? 0 : v > 1 ? 1 : v; }
  bool hold(bool condition, float& since, float seconds) {   // true once the condition has lasted long enough
    if (!condition) { since = -1; return false; }
    if (since < 0) since = now;
    return now - since >= seconds;
  }
};
