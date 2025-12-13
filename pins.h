// NOTE: These pins are for the Seeed XIAO RP2040 board
// the pin numbers are labeled eg "P0" on the pinout diagram;
// I have listed the pins in the D_ order to match the kicad schematic.

// arrow key FSR pins
# define right 26 // D0; RIGHT
# define up 27 // D1; UP
# define down 28 // D2; DOWN
# define left 29 // D3; LEFT

// I2C pins, used for the OLED display
# define sda 6 // D4; SDA
# define scl 7 // D5; SCL

// NeoPixel pin (for array of 4 neopixels)
#define neopixel 0 // D6; NEOPIXEL

// I2S pins, used for the audio output
# define data 2 // D8; DIN
# define clock 4 // D9; BCLK
# define frame 3 // D10; LRC