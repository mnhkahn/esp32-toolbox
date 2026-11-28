// TCRT5000 five-way tracking sensor test for ESP32-S3.
// Wire sensor outputs from left to right to GPIO 13, 14, 15, 16, 17.

#include <cyeam_s3_car.h>

namespace board = cyeam::s3_car;

const char *SENSOR_NAMES[board::kLineSensorCount] = {"L2", "L1", "C", "R1", "R2"};

// Most LM393/TCRT5000 tracking modules output LOW when seeing black.
// If your serial output is reversed, change this to HIGH.
const int BLACK_LEVEL = LOW;

void setup() {
  Serial.begin(115200);
  delay(1500);

  for (int i = 0; i < board::kLineSensorCount; i++) {
    pinMode(board::kLineSensorPins[i], INPUT_PULLUP);
  }

  Serial.println();
  Serial.println("TCRT5000 5-way sensor test");
  Serial.print("Pins:");
  for (int i = 0; i < board::kLineSensorCount; i++) {
    Serial.printf(" %s=%u", SENSOR_NAMES[i], static_cast<unsigned>(board::kLineSensorPins[i]));
  }
  Serial.println();
  Serial.println("raw: digitalRead value, black: detected black line");
}

void loop() {
  Serial.print("raw ");
  for (int i = 0; i < board::kLineSensorCount; i++) {
    int raw = digitalRead(board::kLineSensorPins[i]);
    Serial.print(SENSOR_NAMES[i]);
    Serial.print('=');
    Serial.print(raw);
    Serial.print(' ');
  }

  Serial.print("| black ");
  bool anyBlack = false;
  for (int i = 0; i < board::kLineSensorCount; i++) {
    bool black = digitalRead(board::kLineSensorPins[i]) == BLACK_LEVEL;
    Serial.print(SENSOR_NAMES[i]);
    Serial.print('=');
    Serial.print(black ? '1' : '0');
    Serial.print(' ');
    anyBlack = anyBlack || black;
  }

  Serial.print("| line=");
  Serial.println(anyBlack ? "YES" : "NO");
  delay(200);
}
