#pragma once

#include <cJSON.h>
#include <cstdint>

void StartLampMqtt(const uint8_t mac[6]);
cJSON* ConfigureLampMqtt(const cJSON* params);
