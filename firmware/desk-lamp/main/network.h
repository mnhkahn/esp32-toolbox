#pragma once
#include <string>
#include <cJSON.h>
void StartHardwareNetwork();
std::string CurrentIp();
cJSON* HandleNetworkCommand(const std::string& method, const cJSON* params);
