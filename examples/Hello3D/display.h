// The display: change this file to match yours. (The same file in Hello3D and
// Hello3D_Parallel.)
//
// Any driver built on Adafruit_SPITFT works (Adafruit ILI9341, Adafruit ST7735
// and ST7789 Library, ...): change the include, the object and displayBegin().
// For another kind of driver, change displayWidth(), displayHeight() and
// displayWrite() too.
#ifndef SKETCH_DISPLAY_H
#define SKETCH_DISPLAY_H

#include <Adafruit_ILI9341.h>
#include <SPI.h>

// Uncomment for the "Cheap Yellow Display" (ESP32-2432S028R)
// #define DISPLAY_CYD

#if defined(DISPLAY_CYD)

constexpr int DISPLAY_PIN_CS = 15, DISPLAY_PIN_DC = 2, DISPLAY_PIN_RST = -1;
constexpr int DISPLAY_PIN_BACKLIGHT = 21;
constexpr uint32_t DISPLAY_HZ = 40000000;

#else

// The pins of your wiring. SCK and MOSI are the default SPI pins of the board
#if defined(ARDUINO_ARCH_RP2040)
constexpr int DISPLAY_PIN_CS = 17, DISPLAY_PIN_DC = 20, DISPLAY_PIN_RST = 21;
#else
constexpr int DISPLAY_PIN_CS = 5, DISPLAY_PIN_DC = 16, DISPLAY_PIN_RST = 17;
#endif
constexpr int DISPLAY_PIN_BACKLIGHT = -1;  // -1: not connected to a pin
// The frame rate depends on it. Raise it as far as the picture stays clean
constexpr uint32_t DISPLAY_HZ = 24000000;

#endif

Adafruit_ILI9341 display(DISPLAY_PIN_CS, DISPLAY_PIN_DC, DISPLAY_PIN_RST);

void displayBegin() {
#if defined(DISPLAY_CYD)
  SPI.begin(14, 12, 13);  // SCK, MISO, MOSI
#endif
  display.begin(DISPLAY_HZ);
  display.setRotation(1);  // landscape
  display.fillScreen(0);
  if (DISPLAY_PIN_BACKLIGHT >= 0) {
    pinMode(DISPLAY_PIN_BACKLIGHT, OUTPUT);
    digitalWrite(DISPLAY_PIN_BACKLIGHT, HIGH);
  }
}

int displayWidth() { return display.width(); }
int displayHeight() { return display.height(); }

// Send rows [y, y + rows) of the screen: RGB565 with the high byte first
void displayWrite(int y, int rows, uint16_t *pixels) {
  const int width = displayWidth();
  display.startWrite();
  display.setAddrWindow(0, y, width, rows);
  display.writePixels(pixels, (uint32_t)width * rows, true, true);
  display.endWrite();
}

#endif
