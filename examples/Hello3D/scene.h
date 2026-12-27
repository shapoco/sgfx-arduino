// The scene of Hello3D and Hello3D_Parallel (the same file in both): four shapes
// turning above a checkered floor, with the camera circling around them, and the
// frame rate in the corner.
#ifndef SKETCH_SCENE_H
#define SKETCH_SCENE_H

#include <ShapoGFX.h>
#include <shapoco/gfx2d/fonts.hpp>

using namespace shapoco;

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

static char fpsText[16] = "-- fps";

// Call once per frame: the average of each second
static void countFrame() {
  static uint32_t start = millis();
  static int frames = 0;
  frames++;
  const uint32_t elapsed = millis() - start;
  if (elapsed < 1000) return;
  snprintf(fpsText, sizeof(fpsText), "%.1f fps", frames * 1000.0f / elapsed);
  start += elapsed;
  frames = 0;
}

// The frame rate, on a surface whose first row is the row y of the screen
static void drawFps(const gfx2d::Surface &surface, int y) {
  gfx2d::Graphics2D g(surface);
  g.setFont(&gfx2d::ShapoSansP_s12c09a01w02);
  g.setTextColor(gfx2d::Colors::WHITE);
  g.drawString(4, 4 - y, fpsText);
}

#endif
