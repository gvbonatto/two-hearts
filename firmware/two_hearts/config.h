// Pins and settings. Build one heart with HEART 0 and the other with HEART 1.
#pragma once
#ifndef HEART
#define HEART 0                       // 0 = pink, 1 = blue
#endif

// ---- pins (schematic, sheet 1) ----
constexpr int PIN_SHAKE    = 0;       // spring switch to GND, internal pull-up, wakes from deep sleep
constexpr int PIN_VSYS     = 1;       // battery gauge: VSYS / 2
constexpr int PIN_USB_STAT = 3;       // 0 V no USB, ~1.7 V full, ~2.5 V charging
constexpr int PIN_LED_DATA = 4;
constexpr int PIN_LED_EN   = 5;       // LED supply switch, low at boot
constexpr int PIN_BUZZER   = 10;

// ---- limits that protect the hardware ----
constexpr float LED_CAP     = 0.30f;  // share of full drive; the hardware limit is only the backstop
constexpr float USB_DIM     = 0.60f;  // the USB port may give only 500 mA
constexpr float BATTERY_LOW = 3.60f;  // V: amber blink and a short beep
constexpr float BATTERY_OFF = 3.50f;  // V: everything off, deep sleep
constexpr float USB_PRESENT = 0.80f;  // V on PIN_USB_STAT

// ---- radio ----
constexpr int WIFI_CHANNEL  = 1;
constexpr int DEFAULT_RSSI_1M = -67;  // dBm at 1 m, an estimate: calibrate each pair (send "c" over USB)
constexpr float CALIBRATION_S = 5;
