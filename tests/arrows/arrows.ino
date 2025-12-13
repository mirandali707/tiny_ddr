#include <SPI.h>
#include <Wire.h>
#include <Adafruit_GFX.h>
#include <Adafruit_SSD1306.h>

#define DOWN_BUTTON 2
#define LEFT_BUTTON 3
#define RIGHT_BUTTON 4
#define UP_BUTTON 5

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

// Button state tracking
bool buttonStates[4] = {false, false, false, false}; // UP, DOWN, LEFT, RIGHT
bool lastButtonStates[4] = {false, false, false, false};
unsigned long buttonPressTime[4] = {0, 0, 0, 0};
const unsigned long BUTTON_FLASH_DURATION = 200; // ms

// 'arrow_16px', 16x16px
const unsigned char epd_bitmap_arrow_16px [] PROGMEM = {
	0x01, 0x80, 0x02, 0x40, 0x05, 0xa0, 0x0b, 0xd0, 0x17, 0xe8, 0x2f, 0xf4, 0x5e, 0x7a, 0xb9, 0x9d, 
	0xb5, 0xad, 0x4d, 0xb2, 0x34, 0x2c, 0x05, 0xa0, 0x05, 0xa0, 0x05, 0xa0, 0x02, 0x40, 0x01, 0x80
};
// 'arrow_24px', 24x24px
const unsigned char epd_bitmap_arrow_24px [] PROGMEM = {
	0x00, 0x18, 0x00, 0x00, 0x24, 0x00, 0x00, 0x42, 0x00, 0x00, 0x99, 0x00, 0x01, 0x3c, 0x80, 0x02, 
	0x7e, 0x40, 0x04, 0xff, 0x20, 0x09, 0xff, 0x90, 0x13, 0xe7, 0xc8, 0x27, 0xdb, 0xe4, 0x4f, 0xbd, 
	0xf2, 0x9f, 0x3c, 0xf9, 0xbe, 0x3c, 0x7d, 0xbc, 0xbd, 0x3d, 0x99, 0xa5, 0x99, 0x42, 0x99, 0x42, 
	0x3c, 0xbd, 0x3c, 0x00, 0xbd, 0x00, 0x00, 0xbd, 0x00, 0x00, 0xbd, 0x00, 0x00, 0x99, 0x00, 0x00, 
	0x42, 0x00, 0x00, 0x24, 0x00, 0x00, 0x18, 0x00
};
// 'arrow_30px', 30x30px
const unsigned char epd_bitmap_arrow_30px [] PROGMEM = {
	0x00, 0x03, 0x00, 0x00, 0x00, 0x04, 0x80, 0x00, 0x00, 0x08, 0x40, 0x00, 0x00, 0x13, 0x20, 0x00, 
	0x00, 0x27, 0x90, 0x00, 0x00, 0x4f, 0xc8, 0x00, 0x00, 0x9f, 0xe4, 0x00, 0x01, 0x3f, 0xf2, 0x00, 
	0x02, 0x7f, 0xf9, 0x00, 0x04, 0xfc, 0xfc, 0x80, 0x09, 0xfb, 0x7e, 0x40, 0x13, 0xf7, 0xbf, 0x20, 
	0x27, 0xef, 0xdf, 0x90, 0x4f, 0xcf, 0xcf, 0xc8, 0x9f, 0x8f, 0xc7, 0xe4, 0xbf, 0x2f, 0xd3, 0xf4, 
	0xbe, 0x6f, 0xd9, 0xf4, 0x9c, 0xac, 0xd4, 0xe4, 0x41, 0x2b, 0x52, 0x08, 0x3e, 0x27, 0x91, 0xf0, 
	0x00, 0x2f, 0xd0, 0x00, 0x00, 0x2f, 0xd0, 0x00, 0x00, 0x2f, 0xd0, 0x00, 0x00, 0x2f, 0xd0, 0x00, 
	0x00, 0x2f, 0xd0, 0x00, 0x00, 0x27, 0x90, 0x00, 0x00, 0x13, 0x20, 0x00, 0x00, 0x08, 0x40, 0x00, 
	0x00, 0x04, 0x80, 0x00, 0x00, 0x03, 0x00, 0x00
};

// Array of all bitmaps for convenience. (Total bytes used to store images in PROGMEM = 288)
const int epd_bitmap_allArray_LEN = 3;
const unsigned char* epd_bitmap_allArray[3] = {
	epd_bitmap_arrow_16px,
	epd_bitmap_arrow_24px,
	epd_bitmap_arrow_30px
};

void setup() {
  display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
  display.clearDisplay();
  display.display();
  pinMode(UP_BUTTON, INPUT_PULLUP);
  pinMode(DOWN_BUTTON, INPUT_PULLUP);
  pinMode(LEFT_BUTTON, INPUT_PULLUP);
  pinMode(RIGHT_BUTTON, INPUT_PULLUP);

  randomSeed(analogRead(0));
  for (int i = 0; i < MAX_ARROWS; i++) {
    arrows[i].active = false;
  }
}

void loop() {
  unsigned long now = millis();

  // Read button states
  readButtons();

  // Spawn new arrow
  if (now - lastSpawn > SPAWN_INTERVAL) {
    // Cycle through different arrow types: LEFT (16px), DOWN (24px), UP (30px), RIGHT (geometric)
    static int arrowType = 0;
    pushArrow((ArrowDirection)arrowType);
    arrowType = (arrowType + 1) % 4; // cycle through 0-3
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
  
  // TEMPORARY: Draw all arrows statically next to each other
  drawLeftArrow(ARROW_X_LEFT, SCREEN_HEIGHT / 2);
  drawDownArrow(ARROW_X_DOWN, SCREEN_HEIGHT / 2);
  drawUpArrow(ARROW_X_UP, SCREEN_HEIGHT / 2);
  drawRightArrow(ARROW_X_RIGHT, SCREEN_HEIGHT / 2);
  
  // Original animation code (commented out temporarily)
  /*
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
  */
  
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
  display.drawBitmap(x - 15, y, epd_bitmap_arrow_30px, 30, 30, WHITE);
}

void drawDownArrow(int x, int y) {
  display.drawBitmap(x - 12, y, epd_bitmap_arrow_24px, 24, 24, WHITE);
}

void drawLeftArrow(int x, int y) {
  display.drawBitmap(x - 8, y, epd_bitmap_arrow_16px, 16, 16, WHITE);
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

void readButtons() {
  unsigned long now = millis();
  
  // Read current button states (LOW = pressed due to INPUT_PULLUP)
  buttonStates[0] = !digitalRead(UP_BUTTON);    // UP
  buttonStates[1] = !digitalRead(DOWN_BUTTON);  // DOWN
  buttonStates[2] = !digitalRead(LEFT_BUTTON);   // LEFT
  buttonStates[3] = !digitalRead(RIGHT_BUTTON);  // RIGHT
  
  // Detect button presses (transition from not pressed to pressed)
  for (int i = 0; i < 4; i++) {
    if (buttonStates[i] && !lastButtonStates[i]) {
      // Button just pressed
      buttonPressTime[i] = now;
    }
    lastButtonStates[i] = buttonStates[i];
  }
}

void drawButtonIndicators() {
  unsigned long now = millis();
  
  // Draw button press indicators at the bottom of the screen
  int indicatorY = SCREEN_HEIGHT - 10;
  int indicatorSize = 8;
  
  // UP button indicator
  if (buttonStates[0] || (now - buttonPressTime[0] < BUTTON_FLASH_DURATION)) {
    display.fillRect(ARROW_X_UP - indicatorSize/2, indicatorY, indicatorSize, indicatorSize, WHITE);
  }
  
  // DOWN button indicator
  if (buttonStates[1] || (now - buttonPressTime[1] < BUTTON_FLASH_DURATION)) {
    display.fillRect(ARROW_X_DOWN - indicatorSize/2, indicatorY, indicatorSize, indicatorSize, WHITE);
  }
  
  // LEFT button indicator
  if (buttonStates[2] || (now - buttonPressTime[2] < BUTTON_FLASH_DURATION)) {
    display.fillRect(ARROW_X_LEFT - indicatorSize/2, indicatorY, indicatorSize, indicatorSize, WHITE);
  }
  
  // RIGHT button indicator
  if (buttonStates[3] || (now - buttonPressTime[3] < BUTTON_FLASH_DURATION)) {
    display.fillRect(ARROW_X_RIGHT - indicatorSize/2, indicatorY, indicatorSize, indicatorSize, WHITE);
  }
}


