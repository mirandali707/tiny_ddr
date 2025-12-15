#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <I2S.h>

#ifdef ARDUINO_ARCH_RP2040
#include "pico/multicore.h"
#endif

#include "pins.h"
#include "oled_arrows.h"
#include "bach_ddr_generated.h"

// Define the global display object declared in oled_arrows.h
Adafruit_SSD1306 display(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire);

// Shared state between cores for OLED updates
volatile DDRArrow currentArrow = ARROW_UP;
volatile bool arrowUpdatePending = false;

// Alias generated arrays to match amp_play_bach naming
#define pitches bach_pitches
#define notes   bach_notes

// Audio setup (match amp_play_bach parameters exactly)
#define amplitude   10000.0
#define sample_rate 22050.0
#define sample_bits 16
#define notes_length 138
#define note_length 0.18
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

#ifdef ARDUINO_ARCH_RP2040
// Second core entry: dedicated OLED update loop
void core1_entry() {
  // Initialize OLED display on core 1
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    while (true) {
      delay(100);
    }
  }
  display.clearDisplay();
  display.display();

  for (;;) {
    if (arrowUpdatePending) {
      DDRArrow a = currentArrow;
      arrowUpdatePending = false;

      display.clearDisplay();
      drawArrow24(mapArrow(a), SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2);
      display.display();
    }
    delay(1); // yield to other tasks
  }
}
#endif

void setup() {
  Serial.begin(115200);

#ifdef ARDUINO_ARCH_RP2040
  // Launch dedicated OLED loop on core 1
  multicore_launch_core1(core1_entry);
#else
  // Fallback: initialize OLED on single core boards
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    while (true) {
      delay(100);
    }
  }
  display.clearDisplay();
  display.display();
#endif

  // Initialize I2S audio
  i2s.setBCLK(clock);
  i2s.setDATA(data);
  i2s.setBitsPerSample(sample_bits);
  i2s.begin(sample_rate);
}

void loop() {
  float t=0,tend,duration,amp;
  float dt = 1/sample_rate;
  int16_t sample;
  //
  // loop over notes (now structurally identical to amp_play_bach)
  //
  for (int note = 1; note < (notes_length-1); ++note) {
    float pitch = pitches[notes[note]];
    duration = note_length;
    tend = t+duration;

    // Signal the arrow for this note to the OLED core
    DDRArrow arr = (note < (int)BACH_ARROW_COUNT) ? (DDRArrow)bach_arrows[note] : ARROW_UP;
    currentArrow = arr;
    arrowUpdatePending = true;

    //
    // loop over samples
    //
    while (t < tend) {
      t += dt;
      //
      // taper amplitude at start and end on new notes to eliminate pops
      //
      if ((tend-t) > ((0.9*duration)) && (notes[note] != notes[note-1]))
        amp = amplitude*((1-(tend-t)/duration)/(1-0.9));
      else if (((tend-t) < (0.1*duration)) && (notes[note] != notes[note+1]))
        amp = amplitude*(((tend-t)/duration)/0.1);
      else
        amp = amplitude;
      sample = amp*sin(2*PI*t*pitch);
      //
      // output left and right samples 
      //
      i2s.write(sample);
      i2s.write(sample);
    }
  }
}