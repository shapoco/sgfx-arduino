// Drawing on both cores, a strip of rows at a time.
//
// Copy parallel.hpp and parallel.cpp into the folder of your sketch to use them
// there, and change them as you like. All that depends on the board is in
// parallel.cpp: how the second core is started, how the cores wait for each
// other, and how a strip is sent.
//
//   setup():    parallel::begin(width, displayWrite);
//   each frame: parallel::strips().beginFrame(0, 0, width, height);
//               parallel::run(drawStrips);
//
//   void drawStrips(int core) {  // runs on all cores at the same time
//     gfx2d::Strip strip;
//     for (;;) {
//       const gfx2d::StripStatus status = parallel::strips().acquire(strip);
//       if (status == gfx2d::StripStatus::DONE) return;
//       if (status == gfx2d::StripStatus::BUSY) {
//         parallel::strips().waitFree();
//         continue;
//       }
//       gfx2d::Graphics2D g(strip.target);
//       g.translate(0, -strip.y);
//       // ... draw the screen with g: only the rows of the strip are touched ...
//       parallel::strips().commit(strip);
//     }
//   }
//
// With the 3D renderer, Graphics3D::beginStream() and finishStream() do this loop:
// see Hello3D_Parallel.ino.
#ifndef PARALLEL_HPP
#define PARALLEL_HPP

#include <ShapoGFX.h>

namespace parallel {

// The buffers take width * 2 * STRIP_ROWS * STRIPS bytes (40 KB for a width of 320)
constexpr int STRIP_ROWS = 8;
constexpr int STRIPS = 8;

// The cores that draw. On a chip with one core everything works the same way,
// without the gain
#if defined(ARDUINO_ARCH_ESP32) && defined(CONFIG_FREERTOS_UNICORE)
constexpr int CORES = 1;
#elif defined(ARDUINO_ARCH_ESP32) || defined(ARDUINO_ARCH_RP2040)  // (RP2350 as well)
constexpr int CORES = 2;
#else
constexpr int CORES = 1;
#endif

// Sends rows [y, y + rows) of the screen (RGB565, high byte first) and returns
// when they are sent. Called from the second core
using WriteFunction = void (*)(int y, int rows, uint16_t *pixels);

// Allocates the strips for a screen of this width and starts the second core.
// False if the memory does not suffice
bool begin(int width, WriteFunction write);

// The strips of the frame. They are sent from top to bottom, whichever core
// finishes first
shapoco::gfx2d::StripQueue &strips();

// Calls job(0) on this core and job(1) on the other one at the same time, and
// returns when both are done. The last strips may still be on their way to the
// display: call strips().flush() before using the display in any other way
void run(void (*job)(int core));

}  // namespace parallel

#endif
