#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_NeoPixel.h>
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

// Shared state: FSR pressed mask from core 0 to core 1.
// Bits (LSB first) match order: 0=left, 1=down, 2=up, 3=right.
volatile uint8_t fsrPressedMask = 0;

// Game stage shared between cores:
// 0 = start screen, 1 = "ready?", 2 = "here we go!", 3 = playing, 4 = end screen.
enum GameStage : uint8_t {
  STAGE_START = 0,
  STAGE_READY = 1,
  STAGE_GO    = 2,
  STAGE_PLAYING = 3,
  STAGE_END   = 4
};
volatile GameStage gameStage = STAGE_START;

// Alias generated arrays to match amp_play_bach naming
#define pitches bach_pitches
#define notes   bach_notes

// Audio setup (match amp_play_bach parameters exactly)
#define amplitude   10000.0
#define sample_rate 22050.0
#define sample_bits 16
#define notes_length 138
#define note_length 0.18

// Arrow motion parameters
const float ARROW_LEAD_NOTES        = 2.0f;   // how many note durations it takes an arrow to travel
const int   MAX_ONSCREEN_ARROWS     = 8;      // size of arrow buffer on OLED core
const int   ARROW_START_CENTER_Y    = SCREEN_HEIGHT - 24 / 2;
const int   ARROW_TRAVEL_PIXELS     = ARROW_START_CENTER_Y - RECEPTOR_CENTER_Y;
const float ARROW_TRAVEL_TIME_SEC   = ARROW_LEAD_NOTES * note_length;
const float ARROW_SPEED_PX_PER_SEC  = (float)ARROW_TRAVEL_PIXELS / ARROW_TRAVEL_TIME_SEC; // vertical speed

I2S i2s(OUTPUT);

// NeoPixel setup (4 pixels: up, left, down, right)
#define NUMPIXELS 4
Adafruit_NeoPixel pixels(NUMPIXELS, neopixel, NEO_GRB + NEO_KHZ800);

// FSR threshold to consider an arrow "pressed"
const int FSR_THRESHOLD = 200;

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

// Map Arrow24Direction to a small index [0..3] for arrays
static int indexForDir(Arrow24Direction d) {
  switch (d) {
    case ARROW24_LEFT:  return 0;
    case ARROW24_DOWN:  return 1;
    case ARROW24_UP:    return 2;
    case ARROW24_RIGHT: return 3;
    default:            return 0;
  }
}

// Map DDRArrow to its column center X coordinate
static int columnXForArrow(DDRArrow a) {
  switch (a) {
    case ARROW_LEFT:  return ARROW_COL_LEFT_X;
    case ARROW_DOWN:  return ARROW_COL_DOWN_X;
    case ARROW_UP:    return ARROW_COL_UP_X;
    case ARROW_RIGHT: return ARROW_COL_RIGHT_X;
    default:          return SCREEN_WIDTH / 2;
  }
}

// Poll FSRs and light corresponding NeoPixels.
// NeoPixel order: 0=up, 1=left, 2=down, 3=right.
static void updateFSRLEDs() {
  int fsrUp    = analogRead(up);
  int fsrLeft  = analogRead(left);
  int fsrDown  = analogRead(down);
  int fsrRight = analogRead(right);

  bool pressedUp    = fsrUp    > FSR_THRESHOLD;
  bool pressedLeft  = fsrLeft  > FSR_THRESHOLD;
  bool pressedDown  = fsrDown  > FSR_THRESHOLD;
  bool pressedRight = fsrRight > FSR_THRESHOLD;

  // Update shared pressed mask for core 1 (OLED) to consume.
  uint8_t mask = 0;
  if (pressedLeft)  mask |= (1 << 0);
  if (pressedUp)    mask |= (1 << 1); // down column
  if (pressedDown)  mask |= (1 << 2); // up column
  if (pressedRight) mask |= (1 << 3);
  fsrPressedMask = mask;

  pixels.clear();

  // Down (pink)
  if (pressedDown) {
    pixels.setPixelColor(0, pixels.Color(255, 0, 128));
  }

  // Left (blue)
  if (pressedLeft) {
    pixels.setPixelColor(1, pixels.Color(0, 0, 255));
  }

  // Up (pink)
  if (pressedUp) {
    pixels.setPixelColor(2, pixels.Color(255, 0, 128));
  }

  // Right (blue)
  if (pressedRight) {
    pixels.setPixelColor(3, pixels.Color(0, 0, 255));
  }

  pixels.show();
}

#ifdef ARDUINO_ARCH_RP2040
// Second core entry: dedicated OLED update loop
void core1_entry() {
  struct MovingArrow {
    DDRArrow type;
    float    y;
    bool     active;
  };

  static MovingArrow arrows[MAX_ONSCREEN_ARROWS];
  // For controlling repeat rate of "hits" while an FSR is held.
  // Order: left=0, down=1, up=2, right=3.
  static unsigned long lastHitMs[4] = {0, 0, 0, 0};
  const unsigned long HIT_INTERVAL_MS = 120; // min time between hits per direction

  auto spawnArrow = [&](DDRArrow a) {
    // Find a free slot
    for (int i = 0; i < MAX_ONSCREEN_ARROWS; ++i) {
      if (!arrows[i].active) {
        arrows[i].type   = a;
        // Start centered at bottom of the screen
        arrows[i].y      = ARROW_START_CENTER_Y;
        arrows[i].active = true;
        break;
      }
    }
  };

  // Initialize OLED display on core 1
  if (!display.begin(SSD1306_SWITCHCAPVCC, 0x3C)) {
    while (true) {
      delay(100);
    }
  }
  display.clearDisplay();
  display.display();

  unsigned long lastFrameMs = millis();

  for (;;) {
    // Handle non-playing stages ("start", "ready?", "here we go!") on the OLED.
    GameStage stageSnapshot = gameStage; // read volatile once
    if (stageSnapshot != STAGE_PLAYING) {
      display.clearDisplay();
      display.setTextColor(WHITE);

      int16_t bx, by;
      uint16_t bw, bh;

      if (stageSnapshot == STAGE_START) {
        // Title: "tiny ddr" (lowercase), centered.
        const char *title = "tiny ddr";
        display.setTextSize(2);
        display.getTextBounds(title, 0, 0, &bx, &by, &bw, &bh);
        int16_t titleX = (SCREEN_WIDTH - (int16_t)bw) / 2;
        int16_t titleY = (SCREEN_HEIGHT / 2) - (int16_t)bh;
        display.setCursor(titleX, titleY);
        display.print(title);

        // Subtitle: "press any key 2 begin", if it fits.
        const char *subtitle = "press any key 2 begin";
        display.setTextSize(1);
        display.getTextBounds(subtitle, 0, 0, &bx, &by, &bw, &bh);
        if (bw <= SCREEN_WIDTH) {
          int16_t subX = (SCREEN_WIDTH - (int16_t)bw) / 2;
          int16_t subY = (SCREEN_HEIGHT / 2) + 8;
          display.setCursor(subX, subY);
          display.print(subtitle);
        }
      } else if (stageSnapshot == STAGE_READY) {
        const char *msg = "ready?";
        display.setTextSize(2);
        display.getTextBounds(msg, 0, 0, &bx, &by, &bw, &bh);
        int16_t x = (SCREEN_WIDTH - (int16_t)bw) / 2;
        int16_t y = (SCREEN_HEIGHT - (int16_t)bh) / 2;
        display.setCursor(x, y);
        display.print(msg);
      } else if (stageSnapshot == STAGE_GO) {
        const char *msg = "here we go!";
        display.setTextSize(1); // smaller to help it fit
        display.getTextBounds(msg, 0, 0, &bx, &by, &bw, &bh);
        int16_t x = (SCREEN_WIDTH - (int16_t)bw) / 2;
        int16_t y = (SCREEN_HEIGHT - (int16_t)bh) / 2;
        display.setCursor(x, y);
        display.print(msg);
      } else if (stageSnapshot == STAGE_END) {
        const char *msg = "the end";
        display.setTextSize(2);
        display.getTextBounds(msg, 0, 0, &bx, &by, &bw, &bh);
        int16_t x = (SCREEN_WIDTH - (int16_t)bw) / 2;
        int16_t y = (SCREEN_HEIGHT - (int16_t)bh) / 2;
        display.setCursor(x, y);
        display.print(msg);
      }

      display.display();
      delay(30);
      continue;
    }

    // Check for newly requested arrows from core 0
    if (arrowUpdatePending) {
      DDRArrow a = currentArrow;
      arrowUpdatePending = false;
      spawnArrow(a);
    }
    unsigned long nowMs = millis();
    float dt = (nowMs - lastFrameMs) / 1000.0f;
    if (dt < 0.0f) dt = 0.0f;
    // Clamp dt to avoid giant jumps if something stalls
    if (dt > 0.05f) dt = 0.05f; // ~20 FPS minimum
    lastFrameMs = nowMs;

    // Update arrow positions and cull those that moved off-screen
    for (int i = 0; i < MAX_ONSCREEN_ARROWS; ++i) {
      if (!arrows[i].active) continue;
      arrows[i].y -= ARROW_SPEED_PX_PER_SEC * dt; // move upward
      // Consider arrow off-screen once its center is past the top
      if (arrows[i].y < -24 / 2) {
        arrows[i].active = false;
      }
    }

    // Handle FSR-driven "hits" while buttons are held.
    // Bits in fsrPressedMask are: 0=left,1=down,2=up,3=right.
    uint8_t maskSnapshot = fsrPressedMask; // read volatile once
    for (int i = 0; i < 4; ++i) {
      bool pressed = (maskSnapshot & (1 << i)) != 0;
      if (!pressed) continue;
      if ((nowMs - lastHitMs[i]) < HIT_INTERVAL_MS) continue;

      // Map index -> DDRArrow
      DDRArrow hitArrow;
      switch (i) {
        case 0: hitArrow = ARROW_LEFT;  break;
        case 1: hitArrow = ARROW_DOWN;  break;
        case 2: hitArrow = ARROW_UP;    break;
        case 3: hitArrow = ARROW_RIGHT; break;
        default: hitArrow = ARROW_UP;   break;
      }

      // Find the on-screen arrow of this type closest to the receptor
      int bestIndex = -1;
      float bestDist = 1e9f;
      for (int j = 0; j < MAX_ONSCREEN_ARROWS; ++j) {
        if (!arrows[j].active) continue;
        if (arrows[j].type != hitArrow) continue;
        float dy = arrows[j].y - RECEPTOR_CENTER_Y;
        float dist = dy < 0 ? -dy : dy; // fabs without <cmath>
        if (dist < bestDist) {
          bestDist = dist;
          bestIndex = j;
        }
      }

      // Deactivate the best-matching arrow, if any
      if (bestIndex >= 0) {
        arrows[bestIndex].active = false;
      }

      lastHitMs[i] = nowMs;
    }

    // Render frame
    display.clearDisplay();

    // Always draw receptors at the top of the screen in their columns.
    // If FSR is currently held, draw them filled; otherwise hollow.
    Arrow24Direction dirs[4] = {ARROW24_LEFT, ARROW24_DOWN, ARROW24_UP, ARROW24_RIGHT};
    int xs[4] = {ARROW_COL_LEFT_X, ARROW_COL_DOWN_X, ARROW_COL_UP_X, ARROW_COL_RIGHT_X};
    for (int i = 0; i < 4; ++i) {
      bool pressed = (maskSnapshot & (1 << i)) != 0;
      if (pressed) {
        drawFilledReceptor24(dirs[i], xs[i], RECEPTOR_CENTER_Y);
      } else {
        drawReceptor24(dirs[i], xs[i], RECEPTOR_CENTER_Y);
      }
    }

    // Draw all active moving arrows
    for (int i = 0; i < MAX_ONSCREEN_ARROWS; ++i) {
      if (!arrows[i].active) continue;
      Arrow24Direction dir = mapArrow(arrows[i].type);
      int arrowX = columnXForArrow(arrows[i].type);
      int arrowY = (int)(arrows[i].y + 0.5f);
      drawArrow24(dir, arrowX, arrowY);
    }

    display.display();

    delay(16); // ~60 FPS
  }
}
#endif

void setup() {
  Serial.begin(115200);

  // Initialize NeoPixels
  pixels.begin();
  pixels.clear();
  pixels.show();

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
  // One-time wait for any pad press and intro screens before starting the game and music.
  static bool hasStarted = false;
  static bool songFinished = false;

  // If the song has already finished once, keep showing the end screen and
  // don't replay the music.
  if (songFinished) {
    gameStage = STAGE_END;
    // Let the player still stomp on pads for LEDs, but no audio or arrows.
    updateFSRLEDs();
    delay(20);
    return;
  }

  if (!hasStarted) {
    // First, wait until any key is pressed on the pad.
    while (true) {
      // Reuse existing helper to read FSRs, light NeoPixels, and update fsrPressedMask.
      updateFSRLEDs();
      if (fsrPressedMask != 0) {
        break;
      }
      delay(20);
    }

    // Show "ready?" on the OLED for a fixed time.
    gameStage = STAGE_READY;
    unsigned long t0 = millis();
    while (millis() - t0 < 1000) { // 1 second
      updateFSRLEDs();
      delay(10);
    }

    // Show "here we go!" on the OLED for a fixed time.
    gameStage = STAGE_GO;
    t0 = millis();
    while (millis() - t0 < 1000) { // 1 second
      updateFSRLEDs();
      delay(10);
    }

    // Now transition into the actual gameplay.
    gameStage = STAGE_PLAYING;
    hasStarted = true;
  }

  float t=0,tend,duration,amp;
  float dt = 1/sample_rate;
  int16_t sample;
  static unsigned long sampleCounter = 0;
  //
  // loop over notes (now structurally identical to amp_play_bach)
  //
  for (int note = 1; note < (notes_length-1); ++note) {
    float pitch = pitches[notes[note]];
    duration = note_length;
    tend = t+duration;

    // Signal (on a lead) the arrow whose note will happen ARROW_LEAD_NOTES later.
    // This way, by the time that note starts, its arrow has reached the receptor.
    int leadNotes = (int)ARROW_LEAD_NOTES;
    int arrowNoteIndex = note + leadNotes;
    DDRArrow arr = (arrowNoteIndex < (int)BACH_ARROW_COUNT) ? (DDRArrow)bach_arrows[arrowNoteIndex] : ARROW_UP;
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

      // Periodically poll FSRs and update NeoPixels without
      // disturbing the audio timing too much.
      if ((sampleCounter++ % 200) == 0) {
        updateFSRLEDs();
      }
    }
  }

  // Once we've played through all the notes, mark the song as finished
  // so we don't replay it, and show the end screen on the OLED.
  songFinished = true;
  gameStage = STAGE_END;
}