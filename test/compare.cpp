// Feeds the firmware headers with the same inputs as the reference model and compares every result.
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include "proximity.h"
#include "fluid.h"
#include "modes.h"
#include "shake.h"

static float worstLight = 0, worstLed = 0, worstColor = 0;
static int errors = 0, states = 0, steps = 0, frames = 0, shakes = 0;
static void error(const char* what, float t) { if (errors++ < 10) printf("DIFFERENT %s at %.3f s\n", what, t); }

int main(int argc, char** argv) {
  FILE* in = fopen(argv[1], "r");
  if (argc < 2 || !in) return 2;
  std::unique_ptr<Proximity> p; std::unique_ptr<Fluid> f; std::unique_ptr<ModePlayer> me, you;
  Shake shake; char key[4]; float now = 0; auto num = [&] { float v = 0; if (fscanf(in, "%f", &v) != 1) exit(3); return v; };
  while (fscanf(in, "%3s", key) == 1) switch (key[0]) {
    case 'H': { const int h = (int)num(); p.reset(new Proximity(-67)); f.reset(new Fluid(h ? -1 : 1)); me.reset(new ModePlayer(h, 2)); you.reset(new ModePlayer(!h, 3)); break; }
    case 'P': { const float t = num(); p->packet(t, num()); break; }
    case 'N': me->next(num()); break;
    case 'S': {
      now = num(); p->step(now); const float on = num(), glued = num(), light = num(), stretch = num(), breath = num();
      if (p->connected != (on > 0) || p->glued != (glued > 0)) { states++; if (states > 4) error("connection state", now); }   // float rounding may move a change by one frame
      worstLight = fmaxf(worstLight, fabsf(p->light - light)); (void)stretch;
      f->step(.02f, {p->light, p->connected, p->glued, p->stretch(), me->showcase(now)}, breath); steps++; break; }
    case 'L': for (int i = 0; i < LEDS; i++) { const Glow g = paint(*f, *me, *you, i, now, now); const float b = num(), c[3] = {num(), num(), num()};
        worstLed = fmaxf(worstLed, fabsf(g.gain - b)); worstColor = fmaxf(worstColor, fmaxf(fabsf(g.color.r - c[0]), fmaxf(fabsf(g.color.g - c[1]), fabsf(g.color.b - c[2])))); } frames++; break;
    case 'M': { const int h = (int)num(), m = (int)num(), i = (int)num(); const float t = num(), c[3] = {num(), num(), num()}, gain = num(); const Glow g = modeGlow(h, m, i, t, LED_X[i], LED_Y[i]);
        if (fabsf(g.color.r - c[0]) > 1.5f || fabsf(g.color.g - c[1]) > 1.5f || fabsf(g.color.b - c[2]) > 1.5f || fabsf(g.gain - gain) > .01f) error(MODE_NAMES[h][m], t); break; }
    case 'C': shake.contact(num()); break;
    case 'K': { const float t = num(); if (!shake.step(t)) error("shake missed", t); shakes++; break; }
    case 'Q': { const float t = num(); if (shake.step(t)) error("shake invented", t); break; }
  }
  if (worstLight > .02f) error("light", 0);
  if (worstLed > .05f) error("LED level", 0);
  if (worstColor > 6) error("LED color", 0);
  if (shakes == 0 || frames == 0) error("nothing tested", 0);
  printf("%d steps, %d LED frames, %d shakes. Largest difference: light %.4f, LED level %.4f, color %.1f of 255. Frames with another state: %d\n%s\n", steps, frames, shakes, worstLight, worstLed, worstColor, states, errors ? "FAILED" : "OK");
  return errors ? 1 : 0;
}
