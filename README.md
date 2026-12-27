# ShapoGFX for Arduino

[ShapoGFX](https://github.com/shapoco/shapo-gfx) packaged as an Arduino library:
a 2D/3D graphics library for embedded systems, a scanline software renderer that needs
neither a frame buffer nor a Z buffer, plus a 2D drawing API with bitmap fonts.
It draws into buffers you provide; sending them to the display is up to your display driver.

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

## Example

`examples/demo3d` shows four 3D scenes on any display with a driver built on
`Adafruit_SPITFT`. Install the library "Adafruit ILI9341" (or the one for your display) and
set the display and its pins in `display.h` of the sketch. The "Cheap Yellow Display"
(ESP32-2432S028R) has its settings there already.

The example is made to be simple and to run on many boards: it draws on one core and waits for
each transfer. The versions in
[sgfx-examples](https://github.com/shapoco/sgfx-examples), each made for one board, are faster.

## Compile-time options

The features that are off by default in ShapoGFX itself are all on in this library:
`SHAPOGFX3D_SHADER`, `SHAPOGFX3D_FOG`, `SHAPOGFX3D_DEPTH_OUTPUT`, `SHAPOGFX3D_DEPTH_MAP`,
`SHAPOGFX3D_SKIN`, `SHAPOGFX3D_INTERSECT` and `SHAPOGFX_FORMAT_RGB565`.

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

## Development

`src/`, `LICENSE` and `library.properties` are generated from ShapoGFX, and
`examples/demo3d/src/` from sgfx-examples. Do not edit them here; change them there and run the
generator:

```sh
export SHAPOGFX_PATH=<checkout of shapo-gfx>
export SGFX_EXAMPLES_PATH=<checkout of sgfx-examples>
extras/generate.py                # from the working tree of the checkout
extras/generate.py --ref v1.35.0  # from a tag or commit
extras/generate.py --check        # only check that the files are up to date
extras/check.sh                   # arduino-lint, and a test build for each board
```
