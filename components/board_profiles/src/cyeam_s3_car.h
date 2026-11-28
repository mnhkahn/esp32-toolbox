#pragma once

#include <cstdint>

namespace cyeam {
namespace s3_car {

// ESP32-S3 wiring for the car's L298N, SH1106 and five-way TCRT5000.
constexpr int kMotorEnableA = 5;
constexpr int kMotorInput1 = 6;
constexpr int kMotorInput2 = 7;
constexpr int kMotorEnableB = 8;
constexpr int kMotorInput3 = 9;
constexpr int kMotorInput4 = 10;
constexpr int kOnboardRgbLed = 48;
constexpr int kOledSda = 11;
constexpr int kOledScl = 12;

// Leftmost to rightmost.
constexpr std::uint8_t kLineSensorPins[] = {13, 14, 15, 16, 17};
constexpr int kLineSensorCount = sizeof(kLineSensorPins) / sizeof(kLineSensorPins[0]);

}  // namespace s3_car
}  // namespace cyeam
