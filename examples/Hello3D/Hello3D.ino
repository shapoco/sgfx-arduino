// Hello World of the 3D renderer of ShapoGFX: four shapes turning above a
// checkered floor. The scene is in scene.h.
//
// 1. Install the library "Adafruit ILI9341" (or the one for your display).
// 2. Set the display and its pins in display.h.
//
// This is the simple way to draw, on one core. Hello3D_Parallel draws the same
// scene faster, on both cores.
#include <ShapoGFX.h>

#include "display.h"
#include "scene.h"

// The picture is drawn and sent a strip of rows at a time, so no frame buffer is
// needed: only this strip and the working memory of the 3D renderer
constexpr int MAX_WIDTH = 480;
constexpr int STRIP_ROWS = 16;
static uint16_t strip[MAX_WIDTH * STRIP_ROWS];
static uint8_t arena[64 * 1024];

static void drawScene() {
  const int width = displayWidth(), height = displayHeight();
  g3d.beginRender();
  for (int y = 0; y < height; y += STRIP_ROWS) {
    const int rows = min(STRIP_ROWS, height - y);
    const gfx2d::Surface surface = {gfx2d::PixelFormat::RGB565_SWAPPED, (int16_t)width, (int16_t)rows,
                                    (uint32_t)width * 2, strip};
    g3d.render(0, y, width, rows, surface);
    drawFps(surface, y);
    displayWrite(y, rows, strip);
  }
  g3d.endRender();
}

void setup() {
  displayBegin();
  const int width = displayWidth(), height = displayHeight();
  g3d.init(width, height, arena, sizeof(arena));
  g3d.setPerspectiveProjection(radians(50), (float)width / height, 0.5f, 30);
  g3d.setClearColor({0.05f, 0.08f, 0.2f, 1});
}

void loop() {
  buildScene(millis() * 0.001f);
  drawScene();
  countFrame();
}
