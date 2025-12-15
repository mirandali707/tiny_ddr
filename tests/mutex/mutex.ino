#include <Arduino.h>
#include "pico/mutex.h"

// Shared variable
volatile int sharedCounter = 0;

// Mutex object
mutex_t counterMutex;

// --------------------
// Core 1 code
// --------------------
void setup1() {
  Serial.println("Core 1 setup");
}

void loop1() {
  mutex_enter_blocking(&counterMutex);
  int value = sharedCounter;
  mutex_exit(&counterMutex);

  Serial.print("Core 1 reads sharedCounter = ");
  Serial.println(value);

  delay(1000);
}

// --------------------
// Core 0 code
// --------------------
void setup() {
  Serial.begin(115200);
  while (!Serial && millis() < 3000);

  Serial.println("Core 0 setup");

  // Initialize the mutex
  mutex_init(&counterMutex);
}

void loop() {
  mutex_enter_blocking(&counterMutex);
  sharedCounter++;
  int value = sharedCounter;
  mutex_exit(&counterMutex);

  Serial.print("Core 0 increments sharedCounter to ");
  Serial.println(value);

  delay(500);
}
