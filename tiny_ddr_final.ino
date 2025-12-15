#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <I2S.h>

#include "pins.h"
#include "oled_arrows.h"
#include "bach_ddr_generated.h"

// Define the global display object declared in oled_arrows.h
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire);

// Audio setup
static const float amplitude = 10000.0f;
static const float sample_rate = 22050.0f;
static const int sample_bits = 16;
static const float note_length = 0.18f;  // seconds per note
I2S i2s(OUTPUT);

// Map DDRArrow values to the 24px arrow helper
static Arrow24Direction mapArrow(DDRArrow a) {
  switch (a) {
    case ARROW_UP:    return ARROW24_UP;
    case ARROW_DOWN:  return ARROW24_DOWN;
    case ARROW_LEFT:  return ARROW24_LEFT;
    case ARROW_RIGHT: return ARROW24_RIGHT;
    default:          return ARROW24_UP;
  }
}

void setup() {
  Serial.begin(115200);

  // Initialize OLED display
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    while (true) {
      delay(100);
    }
  }
  display.clearDisplay();
  display.display();

  // Initialize I2S audio
  i2s.setBCLK(clock);
  i2s.setDATA(data);
  i2s.setBitsPerSample(sample_bits);
  i2s.begin(sample_rate);
}

void loop() {
  float t = 0.0f;
  const float dt = 1.0f / sample_rate;

  // Skip the first/last elements so we can taper using neighbors
  for (int n = 1; n < (int)BACH_NOTE_COUNT - 1; ++n) {
    int note_idx = bach_notes[n];
    float pitch = bach_pitches[note_idx];
    float duration = note_length;
    float tend = t + duration;

    // Draw the arrow for this note
    DDRArrow arr = (n < (int)BACH_ARROW_COUNT) ? (DDRArrow)bach_arrows[n] : ARROW_UP;
    display.clearDisplay();
    drawArrow24(mapArrow(arr), SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2);
    display.display();

    // Synthesize audio for this note
    while (t < tend) {
      t += dt;

      // Taper amplitude at start/end to reduce pops
      float amp;
      if ((tend - t) > (0.9f * duration) && (note_idx != bach_notes[n - 1])) {
        amp = amplitude * ((1.0f - (tend - t) / duration) / (1.0f - 0.9f));
      } else if ((tend - t) < (0.1f * duration) && (note_idx != bach_notes[n + 1])) {
        amp = amplitude * (((tend - t) / duration) / 0.1f);
      } else {
        amp = amplitude;
      }

      int16_t sample = (int16_t)(amp * sinf(2 * PI * t * pitch));
      i2s.write(sample);
      i2s.write(sample);  // stereo identical
    }
  }
}