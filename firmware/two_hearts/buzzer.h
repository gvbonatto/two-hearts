// Short chirps on a passive buzzer, played from a small task so the lights never wait. Duty stays at 30 % and the pin rests low.
#pragma once
#include <Arduino.h>
#include "config.h"

struct Chirp { float start, from, to, length; };   // s, Hz, Hz, s
constexpr Chirp SOUND_ON[]      = {{0, 2600, 3100, .06}, {.09, 3100, 3700, .06}, {.18, 3700, 4200, .12}};
#if HEART == 0
constexpr Chirp SOUND_GLUE[]    = {{0, 2600, 3300, .07}, {.24, 3900, 4100, .11}};    // pink asks
#else
constexpr Chirp SOUND_GLUE[]    = {{.11, 3100, 3900, .07}, {.24, 3300, 3500, .11}};  // blue answers
#endif
constexpr Chirp SOUND_MODE[]    = {{0, 2900, 4000, .05}, {.075, 4000, 3500, .06}};
constexpr Chirp SOUND_BATTERY[] = {{0, 3000, 2600, .08}};

class Buzzer {
 public:
  void begin() {
    ledcAttach(PIN_BUZZER, 3000, 10);
    ledcWrite(PIN_BUZZER, 0);
    queue = xQueueCreate(1, sizeof(Tune));
    xTaskCreate([](void* self) { static_cast<Buzzer*>(self)->run(); }, "buzzer", 3072, this, 2, nullptr);
  }
  template <size_t N> void play(const Chirp (&c)[N]) { const Tune t{c, N}; xQueueOverwrite(queue, &t); }
 private:
  struct Tune { const Chirp* chirps; size_t count; };
  QueueHandle_t queue = nullptr;
  void run() {
    Tune tune;
    for (;;) {
      xQueueReceive(queue, &tune, portMAX_DELAY);
      const uint32_t t0 = millis();
      for (size_t i = 0; i < tune.count; i++) {
        const Chirp& c = tune.chirps[i];
        for (;;) {
          const float u = (millis() - t0) / 1000.f - c.start;
          if (u >= c.length) break;
          if (u >= 0) { ledcChangeFrequency(PIN_BUZZER, uint32_t(c.from + (c.to - c.from) * u / c.length), 10); ledcWrite(PIN_BUZZER, 307); }
          vTaskDelay(pdMS_TO_TICKS(4));
        }
        ledcWrite(PIN_BUZZER, 0);
      }
    }
  }
};
