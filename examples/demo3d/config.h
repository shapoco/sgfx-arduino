// Settings of the demo's code in src/ (which this sketch shares with the other
// ports of demo3d: https://github.com/shapoco/sgfx-examples)
#ifndef DEMO3D_CONFIG_H
#define DEMO3D_CONFIG_H

namespace app {

// One core draws
constexpr int DRAW_CORES = 1;
// Rows drawn and sent at a time. More rows are a little faster and take more
// RAM: 2 bytes per pixel
constexpr int STRIP_ROWS = 16;
constexpr bool STREAM = false;
// Seconds between the lines of statistics on the serial console
constexpr float LOG_SECONDS = 5.0f;

}  // namespace app

// Working memory of the 3D renderer, 104 KB in one piece by default. With less,
// triangles may be missing from the scenes
// #define DEMO3D_ARENA_BYTES (80 * 1024)

#endif
