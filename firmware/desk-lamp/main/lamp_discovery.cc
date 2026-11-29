#include "lamp_discovery.h"

#include <cJSON.h>
#include <memory>

namespace LampDiscovery {
std::string State(int mode) {
    if (mode <= 0 || mode >= static_cast<int>(kEffects.size())) return R"({"state":"OFF"})";
    return std::string(R"({"state":"ON","effect":")") + kEffects[mode] + "\"}";
}

int Command(std::string_view payload) {
    // MQTT buffers are length-delimited, unlike the HTTP JSON body.
    const std::string data(payload);
    std::unique_ptr<cJSON, decltype(&cJSON_Delete)> obj(
        cJSON_ParseWithLengthOpts(data.c_str(), data.size() + 1, nullptr, true), cJSON_Delete);
    const auto* state = cJSON_GetObjectItemCaseSensitive(obj.get(), "state");
    if (!cJSON_IsString(state)) return -1;
    const std::string_view value(state->valuestring);
    if (value == "OFF") return 0;
    if (value != "ON") return -1;
    const auto* effect = cJSON_GetObjectItemCaseSensitive(obj.get(), "effect");
    if (!effect) return 6;
    if (cJSON_IsString(effect)) {
        for (size_t i = 1; i < kEffects.size(); ++i)
            if (std::string_view(effect->valuestring) == kEffects[i]) return i;
    }
    return -1;
}

namespace {
using Json = std::unique_ptr<cJSON, decltype(&cJSON_Delete)>;

struct Endpoint {
    const char* platform;
    const char* key;
    const char* role;
    const char* device_name;
    const char* name;
};

constexpr std::array<Endpoint, 8> endpoints{{
    {"light", "lamp", "lamp", "台灯", nullptr},
    {"scene", "reading", "lamp", "台灯", "阅读模式"},
    {"scene", "music", "lamp", "台灯", "音乐律动"},
    {"sensor", "ip", "lamp", "台灯", "IP 地址"},
    {"cover", "curtain", "curtain", "窗帘", nullptr},
    {"button", "power_on", "projector", "投影开机", nullptr},
    {"sensor", "microphone", "microphone", "麦克风", nullptr},
    {"event", "wake", "microphone", "麦克风", "唤醒"},
}};
}

std::array<Message, 8> Config(const std::string& id, std::string_view ip) {
    const std::string base = "mrli/" + id;
    std::array<Message, 8> messages;
    for (size_t i = 0; i < endpoints.size(); ++i) {
        const auto& item = endpoints[i];
        const std::string_view platform = item.platform;
        const std::string_view key = item.key;
        const bool lamp = std::string_view(item.role) == "lamp";
        const bool ip_sensor = platform == "sensor" && key == "ip";
        // Preserve the lamp device and entity IDs used by earlier firmware.
        const std::string device_id = lamp ? id : id + "_" + item.role;
        Json config(cJSON_CreateObject(), cJSON_Delete);
        auto* root = config.get();
        auto* device = cJSON_AddObjectToObject(root, "device");
        const char* identifiers[] = {device_id.c_str()};
        cJSON_AddItemToObject(device, "identifiers", cJSON_CreateStringArray(identifiers, 1));
        cJSON_AddStringToObject(device, "name", item.device_name);
        cJSON_AddStringToObject(device, "manufacturer", "ESP32 Toolbox");
        cJSON_AddStringToObject(device, "model", "ESP32-S3 Desk Lamp");
        if (!ip.empty()) cJSON_AddStringToObject(device, "configuration_url", ("http://" + std::string(ip)).c_str());
        cJSON_AddStringToObject(root, "unique_id", (id + "_" + item.key).c_str());
        if (item.name) cJSON_AddStringToObject(root, "name", item.name);
        else cJSON_AddNullToObject(root, "name");

        cJSON_AddStringToObject(root, "availability_mode", "all");
        auto* availability = cJSON_AddArrayToObject(root, "availability");
        auto add_avail = [&](const std::string& topic) {
            auto* entry = cJSON_CreateObject();
            cJSON_AddStringToObject(entry, "topic", topic.c_str());
            cJSON_AddItemToArray(availability, entry);
        };
        add_avail(base + "/availability");
        if (!ip_sensor) add_avail(base + "/" + item.role + "/available");
        auto topic = [&](const char* field, const char* path) {
            cJSON_AddStringToObject(root, field, (base + path).c_str());
        };
        if (ip_sensor) {
            topic("state_topic", "/ip");
            cJSON_AddStringToObject(root, "entity_category", "diagnostic");
            cJSON_AddStringToObject(root, "icon", "mdi:ip-network");
        } else if (lamp) {
            topic("command_topic", "/set");
            cJSON_AddNumberToObject(root, "qos", 1);
            if (platform == "scene") {
                cJSON_AddStringToObject(root, "payload_on", State(std::string_view(item.key) == "reading" ? 6 : 5).c_str());
            } else {
                topic("state_topic", "/state");
                cJSON_AddStringToObject(root, "schema", "json");
                cJSON_AddBoolToObject(root, "effect", true);
                cJSON_AddBoolToObject(root, "flash", false);
                cJSON_AddBoolToObject(root, "transition", false);
                cJSON_AddItemToObject(root, "effect_list", cJSON_CreateStringArray(kEffects.data() + 1, kEffects.size() - 1));
            }
        } else if (platform == "cover") {
            cJSON_AddStringToObject(root, "device_class", "curtain");
            topic("command_topic", "/curtain/set");
            // No position feedback. A state topic keeps HA out of optimistic mode.
            topic("state_topic", "/curtain/state");
            cJSON_AddBoolToObject(root, "optimistic", false);
        } else if (platform == "button") {
            topic("command_topic", "/projector/set");
            cJSON_AddStringToObject(root, "payload_press", "POWER_ON");
        } else if (platform == "sensor") {
            topic("state_topic", "/microphone/state");
            cJSON_AddStringToObject(root, "icon", "mdi:microphone");
        } else {
            topic("state_topic", "/microphone/wake");
            const char* types[] = {"你好小李"};
            cJSON_AddItemToObject(root, "event_types", cJSON_CreateStringArray(types, 1));
        }
        std::unique_ptr<char, decltype(&cJSON_free)> payload(cJSON_PrintUnformatted(root), cJSON_free);
        if (!payload) throw std::bad_alloc();
        messages[i] = {"homeassistant/" + std::string(platform) + "/" + id + "/" + item.key + "/config", payload.get()};
    }
    return messages;
}
}
