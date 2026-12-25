// Two Hearts: a pair of keychains that sense each other. ESP32-C3, 24 WS2812B LEDs, ESP-NOW.
// Status: compiles in CI and the logic is tested on a computer. Not yet run on the real board.
#include <Adafruit_NeoPixel.h>
#include <Preferences.h>
#include <WiFi.h>
#include <esp_now.h>
#include <esp_sleep.h>
#include <esp_wifi.h>
#include "config.h"
#include "proximity.h"
#include "fluid.h"
#include "modes.h"
#include "shake.h"
#include "buzzer.h"

struct __attribute__((packed)) Packet { uint32_t magic; uint8_t heart, mode, flips; float phase; };
struct Heard { Packet packet; int8_t rssi; uint32_t ms; };
constexpr uint32_t MAGIC = 0x32484D47;
constexpr uint8_t EVERYONE[6] = {255, 255, 255, 255, 255, 255};
constexpr float TAU = 2 * (float)M_PI;

Adafruit_NeoPixel strip(LEDS, PIN_LED_DATA, NEO_GRB + NEO_KHZ800);
Preferences memory;
Proximity proximity(DEFAULT_RSSI_1M);
Fluid fluid(HEART ? -1 : 1);                      // pink waits on the right, blue on the left
ModePlayer me(HEART, 0), you(!HEART, 0);
Shake shake;
Buzzer buzzer;
QueueHandle_t heard, contacts;
uint8_t flips = 0;
float phase = 0, yourPhase = 0, volts = 4, calibrateUntil = 0, calibrationSum = 0;
int calibrationCount = 0;
bool usb = false;

void IRAM_ATTR onContact() { const uint32_t us = micros(); xQueueSendFromISR(contacts, &us, nullptr); }

void onReceive(const esp_now_recv_info_t* info, const uint8_t* data, int length) {
  Heard h;
  if (length != sizeof(Packet)) return;
  memcpy(&h.packet, data, sizeof(Packet));
  if (h.packet.magic != MAGIC || h.packet.heart != !HEART || h.packet.mode >= MODES) return;
  h.rssi = info->rx_ctrl->rssi;
  h.ms = millis();
  xQueueSend(heard, &h, 0);
}

void lightsOff() { strip.clear(); strip.show(); delay(1); digitalWrite(PIN_LED_DATA, LOW); digitalWrite(PIN_LED_EN, LOW); }

void sleepUntilShaken() {
  lightsOff();
  esp_wifi_stop();
#if ESP_IDF_VERSION_MAJOR >= 6                    // renamed in ESP-IDF 6 (Arduino core 4)
  esp_sleep_enable_gpio_wakeup_on_hp_periph_powerdown(1ULL << PIN_SHAKE, ESP_GPIO_WAKEUP_GPIO_LOW);
#else
  esp_deep_sleep_enable_gpio_wakeup(1ULL << PIN_SHAKE, ESP_GPIO_WAKEUP_GPIO_LOW);
#endif
  esp_deep_sleep_start();
}

void readBattery() {
  const float v = analogReadMilliVolts(PIN_VSYS) * 2 / 1000.f;
  volts += (v - volts) * .05f;                    // about 10 s, so a bright moment does not count as an empty cell
  usb = analogReadMilliVolts(PIN_USB_STAT) / 1000.f > USB_PRESENT;
}

void setFlips(uint8_t f) { flips = f; fluid.setSide((HEART ? -1 : 1) * (f & 1 ? -1 : 1)); }

void setup() {
  pinMode(PIN_LED_EN, OUTPUT);
  digitalWrite(PIN_LED_EN, LOW);
  pinMode(PIN_SHAKE, INPUT_PULLUP);
  Serial.begin(115200);
  heard = xQueueCreate(16, sizeof(Heard));
  contacts = xQueueCreate(64, sizeof(uint32_t));
  memory.begin("heart");
  me = ModePlayer(HEART, memory.getUChar("mode", 0) % MODES);
  proximity.calibration = memory.getFloat("rssi1m", DEFAULT_RSSI_1M);
  volts = analogReadMilliVolts(PIN_VSYS) * 2 / 1000.f;
  if (volts < BATTERY_OFF) sleepUntilShaken();

  digitalWrite(PIN_LED_EN, HIGH);
  delay(5);
  strip.begin();
  strip.show();
  buzzer.begin();
  buzzer.play(SOUND_ON);

  WiFi.mode(WIFI_STA);
  esp_wifi_set_channel(WIFI_CHANNEL, WIFI_SECOND_CHAN_NONE);
  esp_now_init();
  esp_now_register_recv_cb(onReceive);
  esp_now_peer_info_t peer = {};
  memcpy(peer.peer_addr, EVERYONE, 6);
  peer.channel = WIFI_CHANNEL;
  esp_now_add_peer(&peer);
  attachInterrupt(digitalPinToInterrupt(PIN_SHAKE), onContact, FALLING);
}

void readCommands(float t) {                      // over the USB port: c = calibrate at 1 m, m = next mode, s = status
  if (!Serial.available()) return;
  switch (Serial.read()) {
    case 'c': calibrateUntil = t + CALIBRATION_S; calibrationSum = calibrationCount = 0; Serial.println("Hold both hearts 1 m apart for 5 s"); break;
    case 'm': me.next(t); break;
    case 's': Serial.printf("%s, %.2f V, %.1f dB from 1 m, connected %d, glued %d\n", MODE_NAMES[HEART][me.mode], volts, proximity.relative(), proximity.connected, proximity.glued); break;
  }
}

void finishCalibration(float t) {
  if (calibrateUntil == 0 || t < calibrateUntil) return;
  calibrateUntil = 0;
  if (calibrationCount < 10) { Serial.println("Too few packets, not saved"); return; }
  proximity.calibration = calibrationSum / calibrationCount;
  memory.putFloat("rssi1m", proximity.calibration);
  Serial.printf("Saved: %.1f dBm at 1 m\n", proximity.calibration);
}

void loop() {
  static float last = 0, lastSent = -1, lastBattery = 0, apartSince = -99, saveAt = 0;
  static bool wasGlued = false;
  const float t = millis() / 1000.f;
  if (t - last < .02f) { delay(1); return; }      // 50 frames a second
  const float dt = min(t - last, .05f);
  last = t;

  // 1. Listen: signal strength tells distance
  Heard h;
  while (xQueueReceive(heard, &h, 0)) {
    proximity.packet(h.ms / 1000.f, h.rssi);
    you.choose(h.packet.mode, t);
    yourPhase = h.packet.phase;
    if (uint8_t(h.packet.flips - flips) < 128 && h.packet.flips != flips) setFlips(h.packet.flips);
    if (calibrateUntil) { calibrationSum += h.rssi; calibrationCount++; }
  }
  proximity.step(t);

  // 2. They touch: chirp (again only after 3 s apart)
  const bool justGlued = proximity.glued && !wasGlued && t - apartSince > 3;
  if (justGlued) buzzer.play(SOUND_GLUE);
  if (wasGlued && !proximity.glued) apartSince = t;
  wasGlued = proximity.glued;

  // 3. Shake: next mode; while glued, swap the contact side of both hearts
  uint32_t us;
  while (xQueueReceive(contacts, &us, 0)) shake.contact(t - (micros() - us) / 1e6f);
  if (shake.step(t)) {
    if (proximity.glued) setFlips(flips + 1);
    else { me.next(t); saveAt = t + SAVE_AFTER_S; buzzer.play(SOUND_MODE); }
  }
  if (saveAt > 0 && t > saveAt) { memory.putUChar("mode", me.mode); saveAt = 0; }

  // 4. Breathe; once connected, blue follows the rhythm of pink
  phase += dt * TAU / (proximity.connected || !HEART ? 3.2f : 4.1f);
  if (HEART && proximity.connected) phase += remainderf(yourPhase - phase, TAU) * min(1.f, dt * 1.6f);
  phase = fmodf(phase + TAU, TAU);
  const float breath = !proximity.connected && !me.breathes() ? .8f : .5f - .5f * cosf(phase);

  // 5. The light flows, the colors mix
  const FluidInput input = {proximity.light, proximity.connected, proximity.glued, proximity.stretch(), me.showcase(t)};
  fluid.step(dt, input, breath);
  const float cap = 255 * LED_CAP * (usb ? USB_DIM : 1);
  const bool warn = !usb && volts < BATTERY_LOW && fmodf(t, 8) < .25f;
  for (int i = 0; i < LEDS; i++) {
    Glow g = paint(fluid, me, you, i, t, t);
    if (warn) g = {{255, 150, 0}, .5f};
    auto pwm = [&](float c) { return uint8_t(cap * g.gain * powf(c / 255, 2.2f) + .5f); };
    strip.setPixelColor(i, pwm(g.color.r), pwm(g.color.g), pwm(g.color.b));
  }
  strip.show();

  // 6. Talk, save, sleep
  if (t - lastSent >= proximity.packetInterval()) {
    const Packet p = {MAGIC, HEART, uint8_t(me.mode), flips, phase};
    esp_now_send(EVERYONE, reinterpret_cast<const uint8_t*>(&p), sizeof p);
    lastSent = t;
  }
  if (t - lastBattery > .5f) {
    readBattery();
    lastBattery = t;
    if (!usb && volts < BATTERY_OFF) sleepUntilShaken();
  }
  static bool beeped = false;
  if (warn && !beeped) buzzer.play(SOUND_BATTERY);
  beeped = warn;
  readCommands(t);
  finishCalibration(t);
}
