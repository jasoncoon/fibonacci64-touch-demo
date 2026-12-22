# Fibonacci Touch Demo

Demo Arduino firmware for Fibonacci64 and Fibonacci128 boards with capacitive touch pads, running on an Adafruit QT Py (SAMD21).

![Fibonacci64 Micro](f64u.png)

### What it does

* Shows an animated pattern, blending through a set of color palettes.
* Touching a pad sends a wave of color out across the board from that pad. Each wave gets a color well apart from those already moving, and waves turn toward white where they cross.
* Boards with buttons: one button steps through the patterns, the other through brightness levels (15, 31, 63, 127, 255, or 16, 32, 64, 96 on the Fibonacci128 HDR 86mm). The pattern and brightness you pick are saved a few seconds after the last press and restored at power-up.
* Perlin Fire and Coronal Mass Ejection (`PixelblazePatterns.h`) are ported from Pixelblaze patterns by Ben Hencke and ZRanger1, by way of the [CycloHex touch demo](https://github.com/jasoncoon/cyclohex-touch-demo). Touching a pad sends the usual waves over the fire. In Coronal Mass Ejection, holding a pad pulls the star toward it instead, and the pad glows; let go and the star drifts back.
* In the polar clouds and drifting clouds patterns (`NoisePatterns.h`, also from the CycloHex), touching a pad sends out a ripple that shifts the colors as it passes, instead of a wave. Holding it also winds the colors around it up into a swirl, which springs back when you let go.
* Boards without buttons: each power-up shows the next pattern.

Patterns: color waves, pride, Perlin Fire, Coronal Mass Ejection, polar clouds, drifting clouds, outward palettes, rotating palettes, outward rainbow, rotating rainbow, cube, Fibonacci chase, wave, vertical fire, rain, phyllotaxis bloom, incremental drift, incremental drift 2, pendulum wave.

The last nine are from the Fibonacci128 touch demo, with thanks to [@AnjinMeili](https://github.com/AnjinMeili). They're adapted from [Aurora](https://github.com/pixelmatix/aurora) and [Sublime's demos](https://github.com/Intrinsically-Sublime/esp8266-fastled-webserver), except Fibonacci chase and phyllotaxis bloom (`AuroraPatterns.h`, `SublimePatterns.h`, `FibonacciPatterns.h`).

### Supported boards

One sketch supports several boards. The settings for each board (LED type and pins, touch pads, buttons, LED map, brightness, wave style) are in [fibonacci64-touch-demo/src/boards/](fibonacci64-touch-demo/src/boards/).

| Board | LEDs | Buttons | PlatformIO env | Arduino IDE define |
|---|---|---|---|---|
| [Fibonacci64 86mm](https://www.evilgeniuslabs.org/fibonacci64) | WS2812B | A2 pattern, A3 brightness | `f64_86mm_ws2812` | `BOARD_F64_86MM_WS2812` (default) |
| [Fibonacci64 Flower](https://www.evilgeniuslabs.org/fibonacci64-flower) | WS2812B | | `f64_flower` | `BOARD_F64_FLOWER` |
| [Fibonacci64 Flower HDR](https://www.evilgeniuslabs.org/fibonacci64-flower-hdr) | SK9822 | A5 pattern, A4 brightness | `f64_flower_hdr` | `BOARD_F64_FLOWER_HDR` |
| [Fibonacci64 Micro v2](https://www.evilgeniuslabs.org/fibonacci64-micro) | WS2812B | | `f64_micro` | `BOARD_F64_MICRO` |
| [Fibonacci64 Micro HDR](https://www.evilgeniuslabs.org/fibonacci64-micro-hdr) | SK9822 | | `f64_micro_hdr` | `BOARD_F64_MICRO_HDR` |
| [Fibonacci64 Micro HDR WS2816](https://www.evilgeniuslabs.org/fibonacci64-micro-hdr-ws2816) | WS2816 | | `f64_micro_hdr_ws2816` | `BOARD_F64_MICRO_HDR_WS2816` |
| [Fibonacci64 Nano](https://www.evilgeniuslabs.org/fibonacci64-nano) | WS2812B | | `f64_nano` | `BOARD_F64_NANO` |
| [One Inch Fibonacci128](https://www.evilgeniuslabs.org/one-inch-fibonacci128) | WS2812B | | `f128_one_inch` | `BOARD_F128_ONE_INCH` |
| Fibonacci128 HDR 86mm | SK9822 | A5 pattern, A4 brightness | `f128_hdr_86mm` | `BOARD_F128_HDR_86MM` |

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

### Wearing or mounting a board the other way up

Perlin Fire, vertical fire and rain have an up and a down. They're the right way up with the QT Py's USB-C port at the bottom. If your board hangs from its USB-C port, such as on a battery holder necklace, build it with `UPSIDE_DOWN` set to 1. For the One Inch Fibonacci128 there's an env for that:

```sh
pio run -e f128_one_inch_necklace -t upload
```

For any other board:

```sh
PLATFORMIO_BUILD_FLAGS="-D UPSIDE_DOWN=1" pio run -e f64_micro -t upload
```

In the Arduino IDE, uncomment the `#define UPSIDE_DOWN 1` line near the top of the sketch.

### Touch calibration

Each pad's untouched reading is measured at power-up, so the same firmware works on any board. Don't touch the pads while it's powering up (a pad that was touched works again once you let go). If a pad triggers by itself or doesn't respond, upload the debug build below and watch its `raw` readings while touching it. The thresholds are in `fibonacci64-touch-demo/src/touch.h`.

### Timing

The animation advances in fixed ticks, 12 ms apart (about 83 frames per second). Patterns get their time, random numbers and touches only from the current tick (`fibonacci64-touch-demo/src/tick.h`), so the same ticks always draw the same frames. If you add a pattern, use `tickMillis()` instead of `millis()`, and `random8()` instead of `random()`.

The debug build prints timing and touch readings every 3 seconds, and picks a pattern when you send its number over serial (0-9, then `a` for 10, `b` for 11 and so on). It works with any board:

```sh
PLATFORMIO_BUILD_FLAGS="-D F64_DEBUG" pio run -e f64_flower -t upload -t monitor
```

In the Arduino IDE, uncomment the `#define F64_DEBUG` line near the top of the sketch instead.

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
