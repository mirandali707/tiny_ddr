/* FSR testing sketch. 
 
Connect one end of FSR to 5V, the other end to Analog 0.
Then connect one end of a 10K resistor from Analog 0 to ground
Connect LED from pin 11 through a resistor to ground 
 
For more information see www.ladyada.net/learn/sensors/fsr.html */

// arrow key FSR pins
# define right 26 // D0; RIGHT
# define up 27 // D1; UP
# define down 28 // D2; DOWN
# define left 29 // D3; LEFT

int fsrAnalogPin = right; 
int fsrReading;      // the analog reading from the FSR resistor divider
 
void setup(void) {
  Serial.begin(9600);   // We'll send debugging information via the Serial monitor
}
 
void loop(void) {
  fsrReading = analogRead(fsrAnalogPin);
  Serial.print("Analog reading = ");
  Serial.println(fsrReading);
  delay(100);
}