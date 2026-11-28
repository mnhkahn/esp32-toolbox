/*
  Based on Arduino-ESP32 ESP_I2S/examples/Simple_tone by Sandeep Mistry,
  with ESP extensions credited upstream to Tomas Pilny, Lucas Saavedra Vaz,
  and anon. See licenses/Arduino-ESP32-LGPL-2.1.md.
  Adapted for Xiaoli ESP32-S3 wiring and USB serial diagnostics.
*/

#include <Arduino.h>
#include <ESP_I2S.h>
#include <cyeam_s3_cam.h>

namespace board = cyeam::s3_cam;

const int frequency = 440;
const int amplitude = 500;
const int sampleRate = 8000;

i2s_data_bit_width_t bps = I2S_DATA_BIT_WIDTH_16BIT;
i2s_mode_t mode = I2S_MODE_STD;
i2s_slot_mode_t slot = I2S_SLOT_MODE_STEREO;

const unsigned int halfWavelength = sampleRate / frequency / 2;

int32_t sample = amplitude;
unsigned int count = 0;

I2SClass i2s;

void setup() {
  Serial.begin(115200);
  delay(1000);
  Serial.println("I2S simple tone");
  Serial.printf("pins: BCLK=%d LRC=%d DIN=%d\n", board::kSpeakerBclk, board::kSpeakerWs, board::kSpeakerData);

  i2s.setPins(board::kSpeakerBclk, board::kSpeakerWs, board::kSpeakerData);

  if (!i2s.begin(mode, sampleRate, bps, slot)) {
    Serial.println("Failed to initialize I2S!");
    while (1) {
      delay(1000);
    }
  }

  Serial.println("I2S started");
}

void loop() {
  if (count % halfWavelength == 0) {
    sample = -1 * sample;
  }

  i2s.write(sample);
  i2s.write(sample >> 8);

  i2s.write(sample);
  i2s.write(sample >> 8);

  count++;
}
