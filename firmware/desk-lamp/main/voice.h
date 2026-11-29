#pragma once

#include <cJSON.h>
#include <esp_http_server.h>
#include <string>
#include <string_view>

void StartHardwareVoice();
std::string_view VoicePhase();
unsigned VoiceWakeCount();
cJSON* HandleVoiceCommand(const std::string& method, const cJSON* params, bool local_diagnostics = false);
esp_err_t SendWakeRecording(httpd_req_t* request);
