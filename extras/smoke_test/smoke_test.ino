// Compiled by extras/check.sh. Includes every public header after Arduino.h and
// links both renderers.
#include <ShapoGFX.h>
#include <shapoco/gfx2d/compressed.hpp>
#include <shapoco/gfx2d/fixed.hpp>
#include <shapoco/gfx2d/fonts.hpp>
#include <shapoco/gfx2d/lvfonts.hpp>
#include <shapoco/gfx2d/noise.hpp>
#include <shapoco/gfx2d/rig.hpp>
#include <shapoco/gfx2d/strip_queue.hpp>
#include <shapoco/gfx2d/surface_alloc.hpp>
#include <shapoco/gfx2d/vg.hpp>
#include <shapoco/gfx3d/rig.hpp>
#include <shapoco/gfx3d/shader.hpp>

using namespace shapoco;

static constexpr int W = 64, H = 64;
static uint16_t pixels[W * H];
static const gfx2d::Surface surface = {gfx2d::PixelFormat::RGB565_SWAPPED, W,
                                       H, W * 2, pixels};
static uint8_t arena[48 * 1024];
static gfx3d::Graphics3D g3d;
static volatile int32_t number = 3 << 16;

void setup() {
  Serial.begin(115200);

  gfx2d::Graphics2D g(surface);
  g.clear(gfx2d::Colors::BLACK);
  g.setFont(&gfx2d::ShapoSansP_s12c09a01w02);
  g.drawString(2, 2, "ShapoGFX");

  g3d.init(W, H, arena, sizeof(arena));
  g3d.setPerspectiveProjection(1.0f, 1.0f, 0.3f, 100.0f);
  g3d.beginScene();
  g3d.lookAt({0, 2, 5}, {0, 0, 0});
  g3d.setDepthMapFlags(gfx3d::DepthMapFlags::WRITE);
  g3d.putCube({0, 0, 0}, {1.5f, 1.5f, 1.5f});
  g3d.endScene();
  g3d.beginRender();
  g3d.render(0, 0, W, H, surface);
  g3d.endRender();

  auto wide = gfx2d::fixed<int32_t, 16>::fromRaw(number);
  number = wide.to<gfx2d::fixed<int32_t, 8>>().raw;
  Serial.println(SHAPOGFX_VERSION_STRING);
}

void loop() {}
