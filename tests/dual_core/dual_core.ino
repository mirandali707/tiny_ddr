#include <Arduino.h>

// Built-in LED pin for Seeed XIAO RP2040
#define LED_PIN LED_BUILTIN

// Code that runs on core 1
void setup1() {
  Serial.println("Core 1 setup running");
}

void loop1() {
  static int counter = 0;
  Serial.print("Hello from Core 1, counter = ");
  Serial.println(counter++);
  delay(1000);
}

// Code that runs on core 0
void setup() {
  pinMode(LED_PIN, OUTPUT);
  Serial.begin(115200);

  // Wait for Serial Monitor
  while (!Serial && millis() < 3000);

  Serial.println("Core 0 setup running");
}

void loop() {
  digitalWrite(LED_PIN, HIGH);
  delay(500);
  digitalWrite(LED_PIN, LOW);
  delay(500);
}
