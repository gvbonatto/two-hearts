<div align="center">

# Two Hearts

**Two keychains that sense each other.**<br>
One glows pink, the other blue. When they meet, their colors mix.

![Two black heart keychains touch and their pink and blue lights mix](docs/meeting.gif)

[![firmware](https://github.com/gvbonatto/two-hearts/actions/workflows/firmware.yml/badge.svg)](https://github.com/gvbonatto/two-hearts/actions/workflows/firmware.yml)
&nbsp; ESP32-C3 &nbsp;·&nbsp; 24 RGB LEDs &nbsp;·&nbsp; ESP-NOW &nbsp;·&nbsp; one black PCB

</div>

> [!IMPORTANT]
> **Status, December 2026:** the boards are ordered and have not arrived yet. The pictures are 3D animations made from the real board files. The firmware compiles and its logic is tested on a computer, but it has **not run on the real board yet**.

## What it does

| When they are | You see |
|---|---|
| **Alone** | Each heart breathes in its own color. |
| **Near** | The light grows and leans towards the other heart. Both breathe in the same rhythm. |
| **Together** | A chirp from both buzzers, then pink and blue swirl into each other. |
| **Pulled apart** | The light stretches and lets go. |
| **Shaken** | Next light mode. Each heart has six of its own. In a backpack it ignores the walking. |

<table>
<tr>
<td width="33%"><img src="docs/assembly.gif" alt="Parts landing on the black heart-shaped board"></td>
<td width="33%"><img src="docs/first-light.gif" alt="The 24 LEDs of the bare board light up one by one"></td>
<td width="33%"><img src="docs/exploded.jpg" alt="Exploded view of two keychains: case, front, light guide, reflector, battery and cover"></td>
</tr>
<tr>
<td align="center">Assembly</td><td align="center">First light</td><td align="center">Inside the case</td>
</tr>
</table>

## How they find each other

There is no distance sensor. Each heart sends small ESP-NOW packets, and the other one measures how strong they arrive.

```mermaid
flowchart LR
  A[Packet from the<br>other heart] --> B[Signal strength<br>RSSI] --> C[Median of 5,<br>then average] --> D{Compared with<br>1 m calibration}
  D -->|weak| E[Alone]
  D -->|above -4 dB| F[Connected]
  D -->|above +8 dB| G[Together]
```

Signal strength is noisy, and a body in the way weakens it a lot. So every state has a separate level to enter and to leave, and must hold for a moment. In simulation, a calibrated pair connects at about 0.6 m and lets go at about 8 m in the open. The real numbers will come with the boards.

The radio does not tell direction. The firmware assumes that pink is on the left and blue on the right; shake them while they touch to swap sides.

## Hardware

<p align="center"><img src="docs/board.jpg" width="520" alt="The assembled black board seen from the component side"></p>

| Part | Choice |
|---|---|
| Board | 2 layers, 60 × 54 mm, black, with 24 slots that let the light through |
| Microcontroller and radio | ESP32-C3-MINI-1 |
| Lights | 24 × WS2812B-2020, facing a reflector for soft, indirect light |
| Shake | Spring vibration switch, which also wakes the board from sleep |
| Sound | Passive buzzer, 2.6 to 4.2 kHz |
| Power | One lithium cell, charged over USB-C, with protection and a battery gauge |

The full schematic is in [docs/schematic.pdf](docs/schematic.pdf).

> [!WARNING]
> This is a personal project with a lithium battery. The design has not been certified. Have someone qualified review it before you build anything from it.

## Firmware

An Arduino sketch in [firmware/two_hearts](firmware/two_hearts).

| File | Job |
|---|---|
| [two_hearts.ino](firmware/two_hearts/two_hearts.ino) | Setup, main loop, radio, battery, sleep |
| [proximity.h](firmware/two_hearts/proximity.h) | Signal strength to alone, connected, together |
| [fluid.h](firmware/two_hearts/fluid.h) | The 24 LEDs as a ring of liquid light |
| [modes.h](firmware/two_hearts/modes.h) | Twelve light modes |
| [shake.h](firmware/two_hearts/shake.h) | A shake on purpose, or just a backpack? |
| [buzzer.h](firmware/two_hearts/buzzer.h) | Chirps |
| [config.h](firmware/two_hearts/config.h) | Pins, limits, settings |

Build it with [arduino-cli](https://arduino.github.io/arduino-cli/), the `esp32` core by Espressif and the `Adafruit NeoPixel` library. Use `HEART=0` for pink and `HEART=1` for blue:

```sh
arduino-cli compile --fqbn esp32:esp32:esp32c3:CDCOnBoot=cdc \
  --build-property "compiler.cpp.extra_flags=-DHEART=0" firmware/two_hearts
```

Upload over USB-C. Then open the serial port, hold the hearts 1 m apart and send `c` to calibrate. `m` changes the mode and `s` prints the status.

## Try it without the hardware

Download the repository and open [simulation/index.html](simulation/index.html) in a browser. Drag the hearts together.

The JavaScript there is the reference model; the firmware is a port of it. On every push, [the test](test) feeds both with the same walk (come closer, touch, leave), and checks that every LED agrees within one brightness step. Some names in the model are in Portuguese, the language it was born in.

## Videos

- [How it is made](https://youtube.com/shorts/exozf8gTTKQ), 44 seconds from bare board to first touch
- [The love story](https://youtu.be/tAFISgAt5b8), a 3D short film
- More on [@gbb_lab](https://www.youtube.com/@gbb_lab)

## Rights

© 2026 gbb_. You are welcome to read and learn from it. There is no open source license yet, so please ask before you reuse or sell it.
