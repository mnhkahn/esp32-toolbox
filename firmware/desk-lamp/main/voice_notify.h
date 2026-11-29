#pragma once
#include <esp_http_server.h>

// A datagram is only a hint to poll the authenticated voice HTTP endpoint.
void RegisterVoiceListener(httpd_req_t* request);
void NotifyVoiceListener();
