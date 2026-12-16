# Fibonacci64 Touch Demo

Demo Arduino firmware for Fibonacci64 boards with capacitive touch pads, running on an Adafruit QT Py (SAMD21).

![Fibonacci64 Micro](f64u.png)

### What it does

* Shows an animated pattern, blending through a set of color palettes.
* Touching a pad sends a wave of color out across the board from that pad.
* Boards with buttons: one button steps through the patterns, the other through brightness levels (15, 31, 63, 127, 255). The pattern and brightness you pick are saved a few seconds after the last press and restored at power-up.
* Boards without buttons: each power-up shows the next pattern.

Patterns: color waves, pride, outward palettes, rotating palettes, outward rainbow, rotating rainbow.

### Supported boards

One sketch supports several boards. The settings for each board (LED type and pins, touch pads and their calibration, buttons, LED map, brightness, wave style) are in [fibonacci64-touch-demo/src/boards/](fibonacci64-touch-demo/src/boards/).

| Board | LEDs | Buttons | PlatformIO env | Arduino IDE define |
|---|---|---|---|---|
| [Fibonacci64 86mm](https://www.evilgeniuslabs.org/fibonacci64) | WS2812B | A2 pattern, A3 brightness | `f64_86mm_ws2812` | `BOARD_F64_86MM_WS2812` (default) |
| [Fibonacci64 Flower](https://www.evilgeniuslabs.org/fibonacci64-flower) | WS2812B | | `f64_flower` | `BOARD_F64_FLOWER` |
| [Fibonacci64 Flower HDR](https://www.evilgeniuslabs.org/fibonacci64-flower-hdr) | SK9822 | A5 pattern, A4 brightness | `f64_flower_hdr` | `BOARD_F64_FLOWER_HDR` |
| [Fibonacci64 Micro v2](https://www.evilgeniuslabs.org/fibonacci64-micro) | WS2812B | | `f64_micro` | `BOARD_F64_MICRO` |
| [Fibonacci64 Micro HDR](https://www.evilgeniuslabs.org/fibonacci64-micro-hdr) | SK9822 | | `f64_micro_hdr` | `BOARD_F64_MICRO_HDR` |
| [Fibonacci64 Nano](https://www.evilgeniuslabs.org/fibonacci64-nano) | WS2812B | | `f64_nano` | `BOARD_F64_NANO` |
| Goggles (two Fibonacci64 boards, one per eye) | WS2812B | | `goggles` | `BOARD_GOGGLES` |

### Building

**PlatformIO** (recommended): libraries are installed automatically.

```sh
pio run -e f64_flower -t upload   # build and upload for one board
pio run                           # build every board
```

**UF2 file**: to install by dragging a file onto the QT Py's boot drive (double-tap reset to get it), convert a PlatformIO build:

```sh
python3 uf2conv.py .pio/build/f64_flower/firmware.bin -c -b 0x2000 -f SAMD21 -o f64_flower.uf2
```

**Arduino IDE**: install the board support and libraries listed below, open `fibonacci64-touch-demo/fibonacci64-touch-demo.ino`, and uncomment the `#define BOARD_...` line for your board near the top. With none uncommented, the 86mm board is built.

### Touch calibration

Each board file lists every touch pad's pin, its untouched (`min`) and touched (`max`) readings, and where its waves start on the board. If a pad triggers by itself or doesn't respond, uncomment the `Serial.print` lines in `handleTouch()` in the sketch and watch the readings in the serial monitor or plotter while touching the pad, then adjust its `min` and `max`.

### Adding a board

1. Copy a similar file in `fibonacci64-touch-demo/src/boards/` and change its settings. Optional settings, and their defaults, are at the bottom of `src/board.h`.
2. If the LEDs are laid out differently, add a map in `src/maps/` (LED coordinates, angles and Fibonacci order) and include it from the board file.
3. Add the board's `BOARD_...` define to `src/board.h`, and an env with that define to `platformio.ini`.

### Dependencies

I developed and tested this sketch with the following board and library versions. The sketch may work with other versions, but these are known to work.

Board: Adafruit QT Py (SAMD21)
* Adafruit SAMD Boards version 1.7.16
* https://adafruit.github.io/arduino-board-index/package_adafruit_index.json

Libraries:
* FastLED v3.10.3: https://github.com/FastLED/FastLED
* Adafruit FreeTouch Library v1.1.3: https://github.com/adafruit/Adafruit_FreeTouch
* FlashStorage_SAMD v1.3.2: https://github.com/khoih-prog/FlashStorage_SAMD
