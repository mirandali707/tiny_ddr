#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#include "pins.h"
#include "oled_arrows.h"

// Define the global display object declared in oled_arrows.h
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire);

void setup() {
  Serial.begin(115200);

  // Initialize OLED display
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    // If the display fails to initialize, halt here
    while (true) {
      delay(100);
    }
  }

  display.clearDisplay();
  display.display();
}

void loop() {
  display.clearDisplay();

  // Compute evenly spaced x positions for 4 arrows across the screen
  int spacing = SCREEN_WIDTH / 5;  // leaves margins on sides
  int centerY = SCREEN_HEIGHT / 2;

  // Draw four 24px arrows: left, down, up, right
  drawArrow24(ARROW24_LEFT,   spacing * 1, centerY);
  drawArrow24(ARROW24_DOWN,   spacing * 2, centerY);
  drawArrow24(ARROW24_UP,     spacing * 3, centerY);
  drawArrow24(ARROW24_RIGHT,  spacing * 4, centerY);

  display.display();

  // Slow down refresh a bit
  delay(100);
}