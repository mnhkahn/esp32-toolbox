#pragma once

namespace cyeam {
namespace s3_cam {

// GOOUUU ESP32-S3-CAM V1.5 pinout. Values are plain integers so this
// header works with both ESP-IDF and Arduino.
constexpr int kCameraD0 = 11;
constexpr int kCameraD1 = 9;
constexpr int kCameraD2 = 8;
constexpr int kCameraD3 = 10;
constexpr int kCameraD4 = 12;
constexpr int kCameraD5 = 18;
constexpr int kCameraD6 = 17;
constexpr int kCameraD7 = 16;
constexpr int kCameraXclk = 15;
constexpr int kCameraPclk = 13;
constexpr int kCameraVsync = 6;
constexpr int kCameraHref = 7;
constexpr int kCameraSda = 4;
constexpr int kCameraScl = 5;
constexpr int kCameraPowerDown = -1;
constexpr int kCameraReset = -1;
constexpr int kCameraXclkHz = 20000000;

constexpr int kMicBclk = 2;
constexpr int kMicWs = 1;
constexpr int kMicData = 42;
constexpr int kSpeakerBclk = 40;
constexpr int kSpeakerWs = 41;
constexpr int kSpeakerData = 39;
constexpr int kOnboardRgbLed = 48;
constexpr int kUart0Tx = 43;
constexpr int kUart0Rx = 44;

}  // namespace s3_cam
}  // namespace cyeam
