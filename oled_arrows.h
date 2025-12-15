#pragma once

#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <pgmspace.h>

// Basic display geometry
#ifndef SCREEN_WIDTH
#define SCREEN_WIDTH 128
#endif

#ifndef SCREEN_HEIGHT
#define SCREEN_HEIGHT 64
#endif

// Column centers for arrows/receptors (left-to-right: left, down, up, right)
const int ARROW_COL_LEFT_X  = SCREEN_WIDTH / 8;
const int ARROW_COL_DOWN_X  = (SCREEN_WIDTH * 3) / 8;
const int ARROW_COL_UP_X    = (SCREEN_WIDTH * 5) / 8;
const int ARROW_COL_RIGHT_X = (SCREEN_WIDTH * 7) / 8;

// Receptor vertical placement (near top of screen)
const int RECEPTOR_MARGIN_TOP = 2;          // small top margin in pixels
const int RECEPTOR_CENTER_Y   = RECEPTOR_MARGIN_TOP + 24 / 2; // assuming 24px-tall receptor

// 24x24 arrow bitmap (same as in tests/oled_display_arrows/oled_display_arrows.ino)
static const unsigned char epd_bitmap_arrow_24px[] PROGMEM = {
    0x00, 0x18, 0x00, 0x00, 0x24, 0x00, 0x00, 0x42, 0x00, 0x00, 0x99, 0x00, 0x01, 0x3c, 0x80, 0x02,
    0x7e, 0x40, 0x04, 0xff, 0x20, 0x09, 0xff, 0x90, 0x13, 0xe7, 0xc8, 0x27, 0xdb, 0xe4, 0x4f, 0xbd,
    0xf2, 0x9f, 0x3c, 0xf9, 0xbe, 0x3c, 0x7d, 0xbc, 0xbd, 0x3d, 0x99, 0xa5, 0x99, 0x42, 0x99, 0x42,
    0x3c, 0xbd, 0x3c, 0x00, 0xbd, 0x00, 0x00, 0xbd, 0x00, 0x00, 0xbd, 0x00, 0x00, 0x99, 0x00, 0x00,
    0x42, 0x00, 0x00, 0x24, 0x00, 0x00, 0x18, 0x00
};

// arrow receptor (hollow arrow, at the top of the screen)
const unsigned char epd_bitmap_FINAL_RECEPTOR [] PROGMEM = {
	0x00, 0x18, 0x00, 0x00, 0x24, 0x00, 0x00, 0x42, 0x00, 0x00, 0x81, 0x00, 0x01, 0x00, 0x80, 0x02, 
	0x00, 0x40, 0x04, 0x00, 0x20, 0x08, 0x00, 0x10, 0x10, 0x00, 0x08, 0x20, 0x00, 0x04, 0x40, 0x00, 
	0x02, 0x80, 0x00, 0x01, 0x80, 0x00, 0x01, 0x80, 0x81, 0x01, 0x81, 0x81, 0x81, 0x42, 0x81, 0x42, 
	0x3c, 0x81, 0x3c, 0x00, 0x81, 0x00, 0x00, 0x81, 0x00, 0x00, 0x81, 0x00, 0x00, 0x81, 0x00, 0x00, 
	0x42, 0x00, 0x00, 0x24, 0x00, 0x00, 0x18, 0x00
};

// 'FILLED_RECEPTOR', 24x24px
const unsigned char epd_bitmap_FILLED_RECEPTOR [] PROGMEM = {
	0x00, 0x18, 0x00, 0x00, 0x3c, 0x00, 0x00, 0x7e, 0x00, 0x00, 0xff, 0x00, 0x01, 0xff, 0x80, 0x03, 
	0xff, 0xc0, 0x07, 0xff, 0xe0, 0x0f, 0xff, 0xf0, 0x1f, 0xff, 0xf8, 0x3f, 0xff, 0xfc, 0x7f, 0xff, 
	0xfe, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0xff, 0x7e, 0xff, 0x7e, 
	0x3c, 0xff, 0x3c, 0x00, 0xff, 0x00, 0x00, 0xff, 0x00, 0x00, 0xff, 0x00, 0x00, 0xff, 0x00, 0x00, 
	0x7e, 0x00, 0x00, 0x3c, 0x00, 0x00, 0x18, 0x00
};

// Arrow directions
enum Arrow24Direction {
  ARROW24_UP,
  ARROW24_RIGHT,
  ARROW24_DOWN,
  ARROW24_LEFT
};

// The sketch that includes this header must define this object:
//   Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire);
extern Adafruit_SSD1306 display;

// Helper to draw a 24x24 arrow centered at (cx, cy) pointing in one of four directions.
inline void drawArrow24(Arrow24Direction dir, int cx, int cy) {
  const uint8_t w = 24;
  const uint8_t h = 24;
  const uint8_t bytesPerRow = (w + 7) / 8; // 3

  for (uint8_t y = 0; y < h; ++y) {
    for (uint8_t x = 0; x < w; ++x) {
      uint16_t byteIndex = y * bytesPerRow + (x / 8);
      uint8_t b = pgm_read_byte(&epd_bitmap_arrow_24px[byteIndex]);
      bool on = b & (0x80 >> (x & 0x07));
      if (!on) continue;

      // Rotate in 90-degree steps based on direction
      uint8_t rx, ry;
      switch (dir) {
        case ARROW24_UP:    // 0 degrees
          rx = x;
          ry = y;
          break;
        case ARROW24_LEFT: // 90 degrees
          rx = y;
          ry = (h - 1) - x;
          break;
        case ARROW24_DOWN:  // 180 degrees
          rx = (w - 1) - x;
          ry = (h - 1) - y;
          break;
        case ARROW24_RIGHT:  // 270 degrees
        default:
          rx = (w - 1) - y;
          ry = x;
          break;
      }

      int16_t dx = cx - (w / 2) + rx;
      int16_t dy = cy - (h / 2) + ry;
      display.drawPixel(dx, dy, WHITE);
    }
  }
}

// Helper to draw a 24x24 hollow receptor arrow centered at (cx, cy)
// using the same rotation logic as drawArrow24.
inline void drawReceptor24(Arrow24Direction dir, int cx, int cy) {
  const uint8_t w = 24;
  const uint8_t h = 24;
  const uint8_t bytesPerRow = (w + 7) / 8; // 3

  for (uint8_t y = 0; y < h; ++y) {
    for (uint8_t x = 0; x < w; ++x) {
      uint16_t byteIndex = y * bytesPerRow + (x / 8);
      uint8_t b = pgm_read_byte(&epd_bitmap_FINAL_RECEPTOR[byteIndex]);
      bool on = b & (0x80 >> (x & 0x07));
      if (!on) continue;

      uint8_t rx, ry;
      switch (dir) {
        case ARROW24_UP:    // 0 degrees
          rx = x;
          ry = y;
          break;
        case ARROW24_LEFT: // 90 degrees
          rx = y;
          ry = (h - 1) - x;
          break;
        case ARROW24_DOWN:  // 180 degrees
          rx = (w - 1) - x;
          ry = (h - 1) - y;
          break;
        case ARROW24_RIGHT:  // 270 degrees
        default:
          rx = (w - 1) - y;
          ry = x;
          break;
      }

      int16_t dx = cx - (w / 2) + rx;
      int16_t dy = cy - (h / 2) + ry;
      display.drawPixel(dx, dy, WHITE);
    }
  }
}

// Helper to draw a 24x24 filled receptor arrow centered at (cx, cy)
// using the same rotation logic as drawArrow24.
inline void drawFilledReceptor24(Arrow24Direction dir, int cx, int cy) {
  const uint8_t w = 24;
  const uint8_t h = 24;
  const uint8_t bytesPerRow = (w + 7) / 8; // 3

  for (uint8_t y = 0; y < h; ++y) {
    for (uint8_t x = 0; x < w; ++x) {
      uint16_t byteIndex = y * bytesPerRow + (x / 8);
      uint8_t b = pgm_read_byte(&epd_bitmap_FILLED_RECEPTOR[byteIndex]);
      bool on = b & (0x80 >> (x & 0x07));
      if (!on) continue;

      uint8_t rx, ry;
      switch (dir) {
        case ARROW24_UP:    // 0 degrees
          rx = x;
          ry = y;
          break;
        case ARROW24_LEFT: // 90 degrees
          rx = y;
          ry = (h - 1) - x;
          break;
        case ARROW24_DOWN:  // 180 degrees
          rx = (w - 1) - x;
          ry = (h - 1) - y;
          break;
        case ARROW24_RIGHT:  // 270 degrees
        default:
          rx = (w - 1) - y;
          ry = x;
          break;
      }

      int16_t dx = cx - (w / 2) + rx;
      int16_t dy = cy - (h / 2) + ry;
      display.drawPixel(dx, dy, WHITE);
    }
  }
}
