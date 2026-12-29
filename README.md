# ShapoGFX for Arduino

[ShapoGFX](https://github.com/shapoco/shapo-gfx) packaged as an Arduino library:
a 2D/3D graphics library for embedded systems, a scanline software renderer that needs
neither a frame buffer nor a Z buffer, plus a 2D drawing API with bitmap fonts.
It draws into buffers you provide; sending them to the display is up to your display driver.

**This library is still experimental.** It is not registered in the Library Manager yet: download this
repository as a ZIP file (**Code > Download ZIP**) and install it with
**Sketch > Include Library > Add .ZIP Library...** in the Arduino IDE.

- [Reference manual](https://shapoco.github.io/shapo-gfx/ref/)
- Boards: ESP32 family ([arduino-esp32](https://github.com/espressif/arduino-esp32)) and
  RP2040 / RP2350 ([arduino-pico](https://github.com/earlephilhower/arduino-pico)).
  AVR boards are not supported (ShapoGFX needs the C++17 standard library).

## Usage

Include `ShapoGFX.h` first: Arduino finds the library by it. The other headers can follow.

```cpp
#include <ShapoGFX.h>
#include <shapoco/gfx2d/fonts.hpp>

using namespace shapoco;

static uint16_t strip[320 * 40];
static const gfx2d::Surface surface = {
    gfx2d::PixelFormat::RGB565_SWAPPED, 320, 40, 320 * 2, strip};

void setup() {
  gfx2d::Graphics2D g(surface);
  g.clear(gfx2d::Colors::BLACK);
  g.setFont(&gfx2d::ShapoSansP_s12c09a01w02);
  g.drawString(8, 8, "Hello, ShapoGFX");
  // ... send strip to the display ...
}

void loop() {}
```

## Examples

Both show a cube, a cone, a sphere and a torus turning above a checkered floor, with the frame rate in
the corner:

- `examples/Hello3D` draws on one core, in the simplest way.
- `examples/Hello3D_Parallel` draws the same scene on both cores. While one core sends a strip of
  the picture to the display, the other one draws the next, or prepares the next frame.

They work on any display with a driver built on `Adafruit_SPITFT`. Install the library
"Adafruit ILI9341" (or the one for your display) and set the display and its pins in `display.h` of
the sketch. The "Cheap Yellow Display" (ESP32-2432S028R) has its settings there already.

To draw on both cores in a sketch of your own, copy `parallel.hpp` and `parallel.cpp` of
`Hello3D_Parallel` into its folder. All that depends on the board is in `parallel.cpp`; change it as
you like. They work for 2D drawing as well: see the comment in `parallel.hpp`.

Frame rates measured on a few boards with ShapoGFX 1.36.2, as an example:

| Board | Display | Hello3D | Hello3D_Parallel |
|---|---|---:|---:|
| "Cheap Yellow Display" (ESP32) | 320x240, SPI 40 MHz | 16.7 fps | 28.0 fps |
| M5Stack CoreS3 (ESP32-S3) | 320x240, SPI, M5GFX | 20.1 fps | 28.1 fps |
| M5Stack CoreP4X (ESP32-P4) | 480x480, M5GFX | 23.8 fps | 33.5 fps |
| Waveshare RP2350-Touch-LCD-2 | 320x240, SPI, Adafruit ST7789 | 14.3 fps | 21.5 fps |

With an SPI display, sending the picture sets the limit: 320x240 pixels take 31 ms at 40 MHz, but
51 ms at 24 MHz, the default of `display.h`.

On the RP2350 the code runs from flash through a cache of 16 KB, and the frame rate depends on where the
linker happens to put it: `Hello3D` ran at 12 to 15 fps with different versions of the library.

Larger demos, each made for one board, are in
[sgfx-examples](https://github.com/shapoco/sgfx-examples).

## Compile-time options

The features that are off by default in ShapoGFX itself are all on in this library:
`SHAPOGFX3D_SHADER`, `SHAPOGFX3D_FOG`, `SHAPOGFX3D_DEPTH_OUTPUT`, `SHAPOGFX3D_DEPTH_MAP`,
`SHAPOGFX3D_SKIN`, `SHAPOGFX3D_INTERSECT` and `SHAPOGFX_FORMAT_RGB565`.

On the RP2040, which has no FPU, `SHAPOGFX3D_FIXED_POINT` is on as well: the 3D renderer calculates
in fixed point. Vertex shaders should use the types `scalar`, `vec2s` and `vec3s`, which are
fixed point there and float on the other boards.

**ESP32 family:** to change an option, put a file named `build_opt.h` next to the sketch.
Its values take precedence over the defaults:

```
-DSHAPOGFX3D_INTERSECT=0 -DSHAPOGFX_FORMAT_RGB565=0
```

**RP2040 / RP2350:** arduino-pico does not read `build_opt.h`. Pass the options with arduino-cli:

```sh
arduino-cli compile -b rp2040:rp2040:rpipico2 \
  --build-property "compiler.cpp.extra_flags=-DSHAPOGFX3D_INTERSECT=0" <sketch>
```

All options are listed in
[Configuration](https://github.com/shapoco/shapo-gfx/blob/main/spec/01_configuration.md).

## Optimization

Arduino cores compile with `-Os` by default, libraries included. The sources of this library ask for
`-O2` instead (`#pragma GCC optimize` at their top), which makes a sketch about 45 KB larger.
Another level chosen in the **Tools > Optimize** menu of arduino-pico is left as it is. The code of
your sketch is not affected.

## Development

`src/`, `LICENSE` and `library.properties` are generated from ShapoGFX. Do not edit them here;
change ShapoGFX and run the generator:

```sh
export SHAPOGFX_PATH=<checkout of shapo-gfx>
extras/generate.py                # from the working tree of the checkout
extras/generate.py --ref v1.36.2  # from a tag or commit
extras/generate.py --check        # only check that the files are up to date
extras/check.sh                   # arduino-lint, and a test build for each board
```
