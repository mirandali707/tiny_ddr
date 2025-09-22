#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>
#include <Adafruit_FreeTouch.h>

#define N_TOUCH 6
#define THRESHOLD 500

// Q touch peripherals
uint8_t touch_pins[N_TOUCH] = {2, 3, 4, 5, 6, 7};
#define DOWN_BUTTON_INDEX 2 
#define LEFT_BUTTON_INDEX 3
#define RIGHT_BUTTON_INDEX 4
#define UP_BUTTON_INDEX 5
Adafruit_FreeTouch* touch_devices[N_TOUCH];

// touch state
int touch_values[N_TOUCH] = {0, 0, 0, 0, 0, 0};
bool pin_touched_now[N_TOUCH] = {false, false, false, false, false, false};
bool pin_touched_past[N_TOUCH] = {false, false, false, false, false, false};

#define SCREEN_WIDTH 128
#define SCREEN_HEIGHT 64

Adafruit_SSD1306 display = Adafruit_SSD1306(SCREEN_WIDTH, SCREEN_HEIGHT, &Wire);

// Arrow geometry
const int ARROW_HEAD_H = 8;
const int ARROW_HALF_W = 7;
const int ARROW_SHAFT_W = 6;
const int ARROW_SHAFT_H = 12;
const int ARROW_TOTAL_H = ARROW_HEAD_H + ARROW_SHAFT_H;

// Arrow x-coordinates (left to right: left, down, up, right)
const int ARROW_X_LEFT = SCREEN_WIDTH / 4;
const int ARROW_X_DOWN = SCREEN_WIDTH / 2 - SCREEN_WIDTH / 8;
const int ARROW_X_UP = SCREEN_WIDTH / 2 + SCREEN_WIDTH / 8;
const int ARROW_X_RIGHT = 3 * SCREEN_WIDTH / 4;

// Arrow directions
enum ArrowDirection {
  UP,
  DOWN,
  LEFT,
  RIGHT
};

// Arrow struct
struct Arrow {
  int x;
  int y;
  ArrowDirection direction;
  bool active;
};

// Arrow pool
const int MAX_ARROWS = 6;
Arrow arrows[MAX_ARROWS];

// timing
unsigned long lastSpawn = 0;
const unsigned long SPAWN_INTERVAL = 2000; // ms
const unsigned long FRAME_DELAY = 60;      // ms
const int SPEED_PX = 2;

void setup() {
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.clearDisplay();
  display.display();

  randomSeed(analogRead(0));
  for (int i = 0; i < MAX_ARROWS; i++) {
    arrows[i].active = false;
  }

  // initialize capacitive touch peripherals
  for (int i = 0; i < N_TOUCH; i++) {
    touch_devices[i] = new Adafruit_FreeTouch(touch_pins[i], OVERSAMPLE_1, RESISTOR_100K, FREQ_MODE_NONE);
  }
}

void update_touch() {
  Ptc *ptc = ((Ptc *)PTC);

  for (int i = 0; i < N_TOUCH; i++) {
    // start
    touch_devices[i]->begin();

    // read
    touch_values[i] = touch_devices[i]->measure();

    // reset
    ptc->CTRLA.bit.ENABLE = 0;
    ptc->CTRLA.bit.SWRESET = 1;

    // update the state
    pin_touched_past[i] = pin_touched_now[i];
    pin_touched_now[i] = touch_values[i] > THRESHOLD;
  }
}

void loop() {
  unsigned long now = millis();

  // Update touch sensors
  update_touch();

  // Spawn new arrow
  if (now - lastSpawn > SPAWN_INTERVAL) {
    pushArrow((ArrowDirection)random(4)); // random direction
    lastSpawn = now;
  }

  // Update arrow positions
  for (int i = 0; i < MAX_ARROWS; i++) {
    if (arrows[i].active) {
      arrows[i].y -= SPEED_PX;
      if (arrows[i].y < -ARROW_TOTAL_H) {
        arrows[i].active = false; // off-screen -> destroy
      }
    }
  }

  // Draw frame
  display.clearDisplay();
  for (int i = 0; i < MAX_ARROWS; i++) {
    if (arrows[i].active) {
      switch (arrows[i].direction) {
        case UP:
          drawUpArrow(arrows[i].x, arrows[i].y);
          break;
        case DOWN:
          drawDownArrow(arrows[i].x, arrows[i].y);
          break;
        case LEFT:
          drawLeftArrow(arrows[i].x, arrows[i].y);
          break;
        case RIGHT:
          drawRightArrow(arrows[i].x, arrows[i].y);
          break;
      }
    }
  }
  
  // Draw button press indicators
  drawButtonIndicators();
  
  display.display();

  delay(FRAME_DELAY);
}

void pushArrow(ArrowDirection direction) {
  for (int i = 0; i < MAX_ARROWS; i++) {
    if (!arrows[i].active) {
      arrows[i].y = SCREEN_HEIGHT; // start at bottom
      arrows[i].direction = direction;
      arrows[i].active = true;
      
      // Set x-coordinate based on direction
      switch (direction) {
        case LEFT:
          arrows[i].x = ARROW_X_LEFT;
          break;
        case DOWN:
          arrows[i].x = ARROW_X_DOWN;
          break;
        case UP:
          arrows[i].x = ARROW_X_UP;
          break;
        case RIGHT:
          arrows[i].x = ARROW_X_RIGHT;
          break;
      }
      
      break; // use first free slot
    }
  }
}

void drawUpArrow(int x, int y) {
  display.fillTriangle(
    x, y,
    x - ARROW_HALF_W, y + ARROW_HEAD_H,
    x + ARROW_HALF_W, y + ARROW_HEAD_H,
    WHITE
  );
  display.fillRect(
    x - (ARROW_SHAFT_W / 2),
    y + ARROW_HEAD_H,
    ARROW_SHAFT_W,
    ARROW_SHAFT_H,
    WHITE
  );
}

void drawDownArrow(int x, int y) {
  display.fillTriangle(
    x, y + ARROW_TOTAL_H,
    x - ARROW_HALF_W, y + ARROW_TOTAL_H - ARROW_HEAD_H,
    x + ARROW_HALF_W, y + ARROW_TOTAL_H - ARROW_HEAD_H,
    WHITE
  );
  display.fillRect(
    x - (ARROW_SHAFT_W / 2),
    y,
    ARROW_SHAFT_W,
    ARROW_SHAFT_H,
    WHITE
  );
}

void drawLeftArrow(int x, int y) {
  display.fillTriangle(
    x - ARROW_TOTAL_H, y,
    x - ARROW_TOTAL_H + ARROW_HEAD_H, y - ARROW_HALF_W,
    x - ARROW_TOTAL_H + ARROW_HEAD_H, y + ARROW_HALF_W,
    WHITE
  );
  display.fillRect(
    x - ARROW_TOTAL_H + ARROW_HEAD_H,
    y - (ARROW_SHAFT_W / 2),
    ARROW_SHAFT_H,
    ARROW_SHAFT_W,
    WHITE
  );
}

void drawRightArrow(int x, int y) {
  display.fillTriangle(
    x + ARROW_TOTAL_H, y,
    x + ARROW_TOTAL_H - ARROW_HEAD_H, y - ARROW_HALF_W,
    x + ARROW_TOTAL_H - ARROW_HEAD_H, y + ARROW_HALF_W,
    WHITE
  );
  display.fillRect(
    x + ARROW_TOTAL_H - ARROW_HEAD_H - ARROW_SHAFT_H,
    y - (ARROW_SHAFT_W / 2),
    ARROW_SHAFT_H,
    ARROW_SHAFT_W,
    WHITE
  );
}


void drawButtonIndicators() {
  // Draw button press indicators at the bottom of the screen
  int indicatorY = SCREEN_HEIGHT - 10;
  int indicatorSize = 8;
  
  // UP button indicator (touch pin 7)
  if (pin_touched_now[UP_BUTTON_INDEX]) {
    display.fillRect(ARROW_X_UP - indicatorSize/2, indicatorY, indicatorSize, indicatorSize, WHITE);
  }
  
  // DOWN button indicator (touch pin 4)
  if (pin_touched_now[DOWN_BUTTON_INDEX]) {
    display.fillRect(ARROW_X_DOWN - indicatorSize/2, indicatorY, indicatorSize, indicatorSize, WHITE);
  }
  
  // LEFT button indicator (touch pin 5)
  if (pin_touched_now[LEFT_BUTTON_INDEX]) {
    display.fillRect(ARROW_X_LEFT - indicatorSize/2, indicatorY, indicatorSize, indicatorSize, WHITE);
  }
  
  // RIGHT button indicator (touch pin 6)
  if (pin_touched_now[RIGHT_BUTTON_INDEX]) {
    display.fillRect(ARROW_X_RIGHT - indicatorSize/2, indicatorY, indicatorSize, indicatorSize, WHITE);
  }
}

