#pragma once

#include <cJSON.h>
#include <cstdint>
#include <string>

namespace BootDiag {
enum class Stage : uint8_t {
    Boot = 0,
    SerialReady = 1,
    VoiceStarted = 2,
    LightStarted = 3,
    NetworkStart = 4,
    NetworkOnline = 5,
    NetworkError = 6,
};

void RecordBoot();
void SetStage(Stage stage, const char* note = nullptr);
}

cJSON* HandleDiagCommand(const std::string& method, const cJSON* params);
