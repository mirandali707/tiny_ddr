#include <I2S.h>
#include "Xepher.h"
#include "adpcm_decoder.h"

#define clock 27 // BCLK
#define frame 28 // LRC (auto-handled)
#define data 26 // DIN

I2S i2s(OUTPUT);
IMAState st = {0, 0};

void setup() {
  Serial.begin(115200);

  i2s.setBCLK(clock);
  i2s.setDATA(data);
  i2s.setBitsPerSample(16);
  i2s.begin(audioSampleRate);

  Serial.println("Playing ADPCM audio...");
}

void loop() {

  for (unsigned int i = 0; i < audioDataLen; i++) {
    uint8_t byte = audioData[i];

    // high nibble
    int16_t sample1 = ima_decode_nibble(byte >> 4, st);
    i2s.write(sample1);
    i2s.write(sample1);

    // low nibble
    int16_t sample2 = ima_decode_nibble(byte & 0x0F, st);
    i2s.write(sample2);
    i2s.write(sample2);
  }

  while (1);  // stop
}
