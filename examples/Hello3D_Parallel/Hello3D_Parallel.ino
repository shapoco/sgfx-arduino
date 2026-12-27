// The scene of Hello3D, drawn on both cores: while one core sends a strip of the
// picture to the display, the other one draws the next, or prepares the next
// frame. Compare the frame rates.
//
// 1. Install the library "Adafruit ILI9341" (or the one for your display).
// 2. Set the display and its pins in display.h.
//
// To speed up a sketch of your own the same way, copy parallel.hpp and
// parallel.cpp into its folder and draw as drawScene() does here.
#include <ShapoGFX.h>

#include "display.h"
#include "parallel.hpp"
#include "scene.h"

static uint8_t arena[64 * 1024];  // the working memory of the 3D renderer

// Runs after the 3D picture of each strip is drawn, on the core that drew it
static void drawOverlay(void *, const gfx2d::Strip &strip) { drawFps(strip.target, strip.y); }

// Runs on all cores at the same time: each draws strips until none are left
static void drawStrips(int core) { g3d.finishStream(core); }

static void drawScene() {
  gfx3d::StreamConfig stream;
  stream.queue = &parallel::strips();
  stream.overlay = drawOverlay;

  g3d.beginRender();
  if (g3d.beginStream(stream)) parallel::run(drawStrips);
  g3d.endRender();
}

void setup() {
  displayBegin();
  const int width = displayWidth(), height = displayHeight();
  if (!parallel::begin(width, displayWrite)) {
    Serial.begin(115200);
    for (;;) {
      Serial.println("Not enough memory: reduce STRIPS or STRIP_ROWS in parallel.hpp");
      delay(1000);
    }
  }

  gfx3d::Config config = gfx3d::defaultConfig(width, height, arena, sizeof(arena));
  config.renderContexts = parallel::CORES;  // one for each core that draws
  g3d.init(config);
  g3d.setPerspectiveProjection(radians(50), (float)width / height, 0.5f, 30);
  g3d.setClearColor({0.05f, 0.08f, 0.2f, 1});
}

void loop() {
  buildScene(millis() * 0.001f);
  drawScene();
  countFrame();
}
