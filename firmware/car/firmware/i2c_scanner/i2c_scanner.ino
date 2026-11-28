#include <Wire.h>
#include <cyeam_s3_car.h>

namespace board = cyeam::s3_car;

void setup() {
  Serial.begin(115200);
  delay(3000);
  Wire.begin(board::kOledSda, board::kOledScl);
  Serial.println("Scanning I2C...");

  for (byte addr = 1; addr < 127; addr++) {
    Wire.beginTransmission(addr);
    if (Wire.endTransmission() == 0) {
      Serial.print("Found device at 0x");
      Serial.println(addr, HEX);
    }
  }
  Serial.println("Done.");
}

void loop() {}
