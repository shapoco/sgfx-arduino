// Hello World of ShapoGFX: four shapes turning above a checkered floor, with the
// camera circling around them.
//
// 1. Install the library "Adafruit ILI9341" (or the one for your display).
// 2. Set the display and its pins in display.h.
#include <ShapoGFX.h>

#include "display.h"

using namespace shapoco;

// The picture is drawn and sent a strip of rows at a time, so no frame buffer is
// needed: only this strip and the working memory of the 3D renderer
constexpr int MAX_WIDTH = 480;
constexpr int STRIP_ROWS = 16;
static uint16_t strip[MAX_WIDTH * STRIP_ROWS];
static uint8_t arena[64 * 1024];

static gfx3d::Graphics3D g3d;

// A plain color, darker where the light does not reach
static gfx3d::Material makeMaterial(float r, float g, float b) {
  return {{r, g, b, 1}, {r, g, b, 1}, nullptr, gfx3d::BlendMode::NONE, 0, 0, 0, 0};
}
static const gfx3d::Material LIGHT_GRAY = makeMaterial(0.7f, 0.7f, 0.7f);
static const gfx3d::Material DARK_GRAY = makeMaterial(0.35f, 0.35f, 0.35f);
static const gfx3d::Material RED_PAINT = makeMaterial(1.0f, 0.15f, 0.1f);
static const gfx3d::Material YELLOW_PAINT = makeMaterial(1.0f, 0.85f, 0.1f);
static const gfx3d::Material GREEN_PAINT = makeMaterial(0.1f, 0.8f, 0.2f);
static const gfx3d::Material BLUE_PAINT = makeMaterial(0.15f, 0.35f, 1.0f);

static void putFloor() {
  constexpr int TILES = 8;  // in each direction, 1 x 1 each
  for (int z = 0; z < TILES; z++) {
    for (int x = 0; x < TILES; x++) {
      g3d.setMaterial((x + z) % 2 ? DARK_GRAY : LIGHT_GRAY);
      g3d.putPlane({x - TILES / 2 + 0.5f, 0, z - TILES / 2 + 0.5f}, 1, 1);
    }
  }
}

// Shapes put between this and popState() are at (x, z) above the floor, turning
static void pushTurning(float x, float z, float angle) {
  g3d.pushState();
  g3d.translate(x, 1.2f, z);
  g3d.rotate(angle, 1, 1, 0);
}

static void buildScene(float t) {
  g3d.beginScene();

  // The camera circles around the center of the scene and looks at it
  const float a = t * 0.4f;
  g3d.lookAt({5.5f * cosf(a), 3.5f, 5.5f * sinf(a)}, {0, 0.8f, 0});

  g3d.enableParallelLight({-0.5f, -1, -0.3f}, {0.8f, 0.8f, 0.8f, 1});
  g3d.enableEnvironmentLight({0.3f, 0.3f, 0.3f, 1});

  putFloor();

  pushTurning(-1.3f, -1.3f, t);
  g3d.setMaterial(RED_PAINT);
  g3d.putCube({0, 0, 0}, {1.1f, 1.1f, 1.1f});
  g3d.popState();

  pushTurning(1.3f, -1.3f, t);
  g3d.setMaterial(YELLOW_PAINT);
  g3d.putCone({0, 0, 0}, 0.7f, 0, 1.3f);
  g3d.popState();

  pushTurning(1.3f, 1.3f, t);
  g3d.setMaterial(GREEN_PAINT);
  g3d.putSphereUV({0, 0, 0}, 0.7f);
  g3d.popState();

  pushTurning(-1.3f, 1.3f, t);
  g3d.setMaterial(BLUE_PAINT);
  g3d.putTorus({0, 0, 0}, 0.6f, 0.25f);
  g3d.popState();

  g3d.endScene();
}

static void drawScene() {
  const int width = displayWidth(), height = displayHeight();
  g3d.beginRender();
  for (int y = 0; y < height; y += STRIP_ROWS) {
    const int rows = min(STRIP_ROWS, height - y);
    const gfx2d::Surface surface = {gfx2d::PixelFormat::RGB565_SWAPPED, (int16_t)width, (int16_t)rows,
                                    (uint32_t)width * 2, strip};
    g3d.render(0, y, width, rows, surface);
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
}
