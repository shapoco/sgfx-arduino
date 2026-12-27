// demo3d: four 3D scenes, 20 seconds each, drawn by ShapoGFX without a frame
// buffer: a strip of rows at a time, each sent to the display before the next.
//
// 1. Install the library "Adafruit ILI9341" (or the one for your display).
// 2. Set the display and its pins in display.h.
//
// Needs about 170 KB of RAM: ESP32, ESP32-S3, RP2040, RP2350 and the like. A
// core with an FPU is recommended; the RP2040 has none and is much slower.
//
// The files in src/ are the application itself. They come from
// https://github.com/shapoco/sgfx-examples (demo/demo3d/app).
#include <ShapoGFX.h>

#include "config.h"
#include "display.h"
#include "src/app.hpp"

using namespace shapoco;

static uint16_t *strip = nullptr;

// What the application asks of the platform
void *platform::alloc(size_t bytes, Memory) { return malloc(bytes); }

void setup() {
  Serial.begin(115200);
  displayBegin();
  // The renderer needs its memory in one large piece: first
  app::setup(displayWidth(), displayHeight());
  strip = (uint16_t *)malloc(displayWidth() * app::STRIP_ROWS * sizeof(uint16_t));
  if (!strip) Serial.println("demo3d: no memory for the strip");
}

void loop() {
  if (!strip) {
    delay(1000);
    return;
  }

  static uint32_t last = millis();
  const uint32_t now = millis();
  app::Frame frame = {};  // no touch panel and no buttons
  frame.time = now * 0.001f;
  frame.dt = (now - last) * 0.001f;
  last = now;
  app::update(frame);

  const int width = displayWidth(), height = displayHeight();
  for (int y = 0; y < height; y += app::STRIP_ROWS) {
    const int rows = min(app::STRIP_ROWS, height - y);
    const gfx2d::Surface surface = {gfx2d::PixelFormat::RGB565_SWAPPED, (int16_t)width, (int16_t)rows,
                                    (uint32_t)width * 2, strip};
    gfx2d::Graphics2D g(surface);
    app::draw(g, y, rows, 0);
    displayWrite(y, rows, strip);
  }
}
