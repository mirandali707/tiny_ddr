/* FSR testing sketch. 
 
Connect one end of FSR to 5V, the other end to Analog 0.
Then connect one end of a 10K resistor from Analog 0 to ground
Connect LED from pin 11 through a resistor to ground 
 
For more information see www.ladyada.net/learn/sensors/fsr.html */

// arrow key FSR pins
# define right 26 // D0; RIGHT works
# define up 27 // D1; UP 
# define down 28 // D2; DOWN
# define left 29 // D3; LEFT works

int fsrReadingRight;
int fsrReadingUp;
int fsrReadingDown;
int fsrReadingLeft;
 
void setup(void) {
  Serial.begin(9600);   // We'll send debugging information via the Serial monitor
}
 
void loop(void) {
  fsrReadingRight = analogRead(right);
  fsrReadingUp = analogRead(up);
  fsrReadingDown = analogRead(down);
  fsrReadingLeft = analogRead(left);
  
  // Print tab-separated values for serial plotter
  Serial.print(fsrReadingRight);
  Serial.print("\t");
  Serial.print(fsrReadingUp);
  Serial.print("\t");
  Serial.print(fsrReadingDown);
  Serial.print("\t");
  Serial.println(fsrReadingLeft);
  
  delay(100);
}