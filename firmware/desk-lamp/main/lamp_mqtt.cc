#include "lamp_mqtt.h"
#include "lamp_discovery.h"
#include "light_ring.h"
#include "curtain.h"
#include "network.h"
#include "xgimi_wake.h"
#include "voice.h"

#include <atomic>
#include <cstdio>
#include <cstring>
#include <memory>
#include <stdexcept>
#include <string>
#include <string_view>
#include <esp_crt_bundle.h>
#include <esp_log.h>
#include <mqtt_client.h>
#include <nvs.h>
#include <freertos/FreeRTOS.h>
#include <freertos/task.h>

namespace {
constexpr char kTag[] = "lamp_mqtt";
constexpr char kNamespace[] = "mrli_mqtt";
using Json = std::unique_ptr<cJSON, decltype(&cJSON_Delete)>;
esp_mqtt_client_handle_t client;
std::string device_id, base;
std::atomic<bool> connected{false};
std::atomic<bool> refresh{false};
std::atomic<bool> advertise{false};

struct Store {
    nvs_handle_t handle = 0;
    ~Store() { if (handle) nvs_close(handle); }
};

bool Publish(const std::string& topic, const std::string& payload) {
    return esp_mqtt_client_enqueue(client, topic.c_str(), payload.c_str(), payload.size(), 1, true, true) >= 0;
}

// Slow configuration checks read learned codes from NVS. Keep them off the
// audio task and out of the one-second microphone status update.
void ReportState(void*) {
    int last_mode = -2;
    unsigned last_wake = 0;
    std::string last_phase;
    std::string last_ip;
    unsigned status_ticks = 0;
    for (;;) {
        if (connected.load()) {
            try {
                const std::string ip = CurrentIp();
                const bool ip_changed = !ip.empty() && ip != last_ip;
                const bool discovery = advertise.exchange(false) || ip_changed;
                if (discovery) {
                    for (const auto& msg : LampDiscovery::Config(device_id, ip))
                        if (!Publish(msg.topic, msg.payload)) advertise.store(true);
                }
                const bool force = refresh.exchange(false) || discovery;
                if (force && !Publish(base + "/availability", "online")) refresh.store(true);
                if ((force || ip_changed) && !ip.empty()) {
                    if (Publish(base + "/ip", ip)) last_ip = ip;
                    else refresh.store(true);
                }

                Json light(HandleLightRingCommand("light.status", nullptr), cJSON_Delete);
                const auto* active = cJSON_GetObjectItem(light.get(), "mode");
                const bool ready = cJSON_IsNumber(active) && cJSON_IsTrue(cJSON_GetObjectItem(light.get(), "ready"));
                const int mode = ready ? active->valueint : -1;
                if (force || mode != last_mode) {
                    bool ok = !ready || Publish(base + "/state", LampDiscovery::State(mode));
                    ok = Publish(base + "/lamp/available", ready ? "online" : "offline") && ok;
                    if (ok) last_mode = mode;
                    else refresh.store(true);
                }
                if (discovery || status_ticks++ % 30 == 0) {
                    Json curtain(HandleCurtainCommand("curtain.status", nullptr), cJSON_Delete);
                    bool armed = cJSON_IsTrue(cJSON_GetObjectItem(curtain.get(), "configured")) &&
                                 cJSON_IsTrue(cJSON_GetObjectItem(curtain.get(), "enabled"));
                    Publish(base + "/curtain/available", armed ? "online" : "offline");
                    Json projector(HandleXgimiCommand("xgimi.status", nullptr), cJSON_Delete);
                    Publish(base + "/projector/available",
                            cJSON_IsTrue(cJSON_GetObjectItem(projector.get(), "configured")) ? "online" : "offline");
                }

                const std::string phase(VoicePhase());
                if (force || phase != last_phase) {
                    if (Publish(base + "/microphone/state", phase) &&
                        Publish(base + "/microphone/available", phase == "error" || phase == "starting" ? "offline" : "online"))
                        last_phase = phase;
                    else refresh.store(true);
                }
                const unsigned wake = VoiceWakeCount();
                if (wake != last_wake && !discovery) {
                    // Informational only. Audio and Agent activation stay on the direct LAN path.
                    esp_mqtt_client_publish(client, (base + "/microphone/wake").c_str(),
                                            R"({"event_type":"你好小李"})", 0, 0, false);
                }
                last_wake = wake;
            } catch (const std::exception& e) {
                ESP_LOGW(kTag, "Report hardware state: %s", e.what());
            }
        }
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

void Event(void*, esp_event_base_t, int32_t type, void* raw) {
    auto event = static_cast<esp_mqtt_event_handle_t>(raw);
    if (type == MQTT_EVENT_DISCONNECTED) {
        connected.store(false);
        return;
    }
    if (type == MQTT_EVENT_CONNECTED) {
        esp_mqtt_client_subscribe(client, (base + "/set").c_str(), 1);
        esp_mqtt_client_subscribe(client, (base + "/curtain/set").c_str(), 0);
        esp_mqtt_client_subscribe(client, (base + "/projector/set").c_str(), 0);
        esp_mqtt_client_subscribe(client, "homeassistant/status", 1);
        advertise.store(true);
        connected.store(true);
        return;
    }
    if (type != MQTT_EVENT_DATA || !event->topic || !event->data || event->current_data_offset ||
        event->data_len != event->total_data_len || event->data_len > 256) return;
    std::string_view topic(event->topic, event->topic_len), payload(event->data, event->data_len);
    if (topic == "homeassistant/status" && payload == "online") {
        advertise.store(true);
        return;
    }
    if (event->retain) return;
    try {
        if (topic == base + "/curtain/set") {
            const char* action = payload == "OPEN" ? "curtain.up" : payload == "CLOSE" ? "curtain.down" :
                                 payload == "STOP" ? "curtain.stop" : nullptr;
            if (action) {
                Json result(HandleCurtainCommand(action, nullptr), cJSON_Delete);
            }
        } else if (topic == base + "/projector/set" && payload == "POWER_ON") {
            Json result(HandleXgimiCommand("xgimi.power_on", nullptr), cJSON_Delete);
        } else if (topic == base + "/set") {
            const int mode = LampDiscovery::Command(payload);
            if (mode < 0) return;
            Json args(cJSON_CreateObject(), cJSON_Delete);
            cJSON_AddNumberToObject(args.get(), "mode", mode);
            Json result(HandleLightRingCommand("light.set_mode", args.get()), cJSON_Delete);
            refresh.store(true);
        }
    } catch (const std::exception& e) {
        ESP_LOGW(kTag, "Hardware command failed: %s", e.what());
    }
}
}

cJSON* ConfigureLampMqtt(const cJSON* params) {
    auto uri = cJSON_GetStringValue(cJSON_GetObjectItem(params, "uri"));
    auto user = cJSON_GetStringValue(cJSON_GetObjectItem(params, "username"));
    auto password = cJSON_GetStringValue(cJSON_GetObjectItem(params, "password"));
    if (!uri || (strncmp(uri, "mqtt://", 7) && strncmp(uri, "mqtts://", 8)) ||
        strchr(uri, '@') || strlen(uri) > 240 || !user || !password || strlen(user) > 128 || strlen(password) > 256)
        throw std::runtime_error("Invalid broker connection settings");
    Store store;
    std::unique_ptr<char, decltype(&cJSON_free)> json(cJSON_PrintUnformatted(params), cJSON_free);
    if (!json || nvs_open(kNamespace, NVS_READWRITE, &store.handle) != ESP_OK ||
        nvs_set_str(store.handle, "broker", json.get()) != ESP_OK || nvs_commit(store.handle) != ESP_OK)
        throw std::runtime_error("Cannot save MQTT settings");
    auto result = cJSON_CreateObject();
    cJSON_AddBoolToObject(result, "restart_required", true);
    return result;
}

void StartLampMqtt(const uint8_t mac[6]) {
    Store store;
    if (nvs_open(kNamespace, NVS_READONLY, &store.handle) != ESP_OK) return;
    size_t len = 0;
    if (nvs_get_str(store.handle, "broker", nullptr, &len) != ESP_OK || len > 4096 || !len) return;
    std::string saved(len, '\0');
    if (nvs_get_str(store.handle, "broker", saved.data(), &len) != ESP_OK) return;
    Json cfg(cJSON_Parse(saved.c_str()), cJSON_Delete);
    const char* uri = cJSON_GetStringValue(cJSON_GetObjectItem(cfg.get(), "uri"));
    if (!uri) return;
    char id[32];
    snprintf(id, sizeof(id), "desk_lamp_%02x%02x%02x%02x%02x%02x", mac[0], mac[1], mac[2], mac[3], mac[4], mac[5]);
    device_id = id;
    base = "mrli/" + device_id;
    const std::string availability = base + "/availability";
    esp_mqtt_client_config_t options{};
    options.broker.address.uri = uri;
    if (strncmp(uri, "mqtts://", 8) == 0) options.broker.verification.crt_bundle_attach = esp_crt_bundle_attach;
    options.credentials.client_id = device_id.c_str();
    const char* user = cJSON_GetStringValue(cJSON_GetObjectItem(cfg.get(), "username"));
    if (user && *user) {
        options.credentials.username = user;
        options.credentials.authentication.password = cJSON_GetStringValue(cJSON_GetObjectItem(cfg.get(), "password"));
    }
    options.session.last_will.topic = availability.c_str();
    options.session.last_will.msg = "offline";
    options.session.last_will.qos = 1;
    options.session.last_will.retain = true;
    client = esp_mqtt_client_init(&options);
    if (!client) { ESP_LOGE(kTag, "Cannot initialize MQTT"); return; }
    if (esp_mqtt_client_register_event(client, MQTT_EVENT_ANY, Event, nullptr) != ESP_OK ||
        esp_mqtt_client_start(client) != ESP_OK) {
        esp_mqtt_client_destroy(client);
        ESP_LOGE(kTag, "Cannot start MQTT");
        return;
    }
    if (xTaskCreate(ReportState, "lamp_mqtt_state", 4096, nullptr, 3, nullptr) != pdPASS) {
        esp_mqtt_client_stop(client);
        esp_mqtt_client_destroy(client);
        ESP_LOGE(kTag, "Cannot start lamp state reporting");
    }
}
