#include "../main/lamp_discovery.h"

#include <cassert>
#include <cJSON.h>
#include <memory>
#include <string>
#include <set>

int main() {
    using namespace LampDiscovery;
    const std::string id = "desk_lamp_001122334455";
    const std::string ip = "192.168.1.42";
    const auto descriptions = Config(id, ip);
    const std::string base = "mrli/" + id;
    const char* roles[] = {"lamp", "lamp", "lamp", "lamp", "curtain", "projector", "microphone", "microphone"};
    std::set<std::string> devices, entities;
    for (size_t i = 0; i < descriptions.size(); ++i) {
        const auto& message = descriptions[i];
        std::unique_ptr<cJSON, decltype(&cJSON_Delete)> obj(cJSON_Parse(message.payload.c_str()), cJSON_Delete);
        assert(obj);
        auto get = [&](const char* key) { return cJSON_GetObjectItem(obj.get(), key); };
        auto field = [&](const char* key) {
            const char* value = cJSON_GetStringValue(get(key));
            return std::string(value ? value : "");
        };
        auto ids = cJSON_GetObjectItem(get("device"), "identifiers");
        const std::string device = cJSON_GetStringValue(cJSON_GetArrayItem(ids, 0));
        assert(device == (i < 4 ? id : id + "_" + roles[i]));
        assert(std::string(cJSON_GetStringValue(cJSON_GetObjectItem(get("device"), "configuration_url"))) == "http://" + ip);
        devices.insert(device);
        entities.insert(field("unique_id"));
        assert(field("availability_mode") == "all");
        if (i == 3) {
            assert(cJSON_GetArraySize(get("availability")) == 1);
            assert(!get("command_topic"));
            assert(field("state_topic") == base + "/ip");
            assert(field("entity_category") == "diagnostic");
            assert(field("icon") == "mdi:ip-network");
        } else {
            auto role = cJSON_GetArrayItem(get("availability"), 1);
            assert(cJSON_GetStringValue(cJSON_GetObjectItem(role, "topic")) == base + "/" + roles[i] + "/available");
        }
        assert(message.topic.find(id) != std::string::npos);
        if (i < 3) {
            assert(field("command_topic") == base + "/set");
            if (i == 0) assert(cJSON_GetArraySize(get("effect_list")) == 11);
            else assert(Command(field("payload_on")) == (i == 1 ? 6 : 5));
        } else if (i == 4) {
            assert(field("command_topic") == base + "/curtain/set");
            assert(cJSON_IsFalse(get("optimistic")));
        } else if (i == 5) {
            assert(field("command_topic") == base + "/projector/set" && field("payload_press") == "POWER_ON");
        } else if (i >= 6) {
            assert(!get("command_topic"));
            assert(field("state_topic") == base + (i == 6 ? "/microphone/state" : "/microphone/wake"));
            if (i == 7) assert(std::string(cJSON_GetStringValue(cJSON_GetArrayItem(get("event_types"), 0))) == "你好小李");
        }
    }
    assert(devices.size() == 4 && entities.size() == 8);
    for (int mode = 0; mode < 12; ++mode) assert(Command(State(mode)) == mode);
    assert(Command(R"({"state":"ON"})") == 6);
    assert(Command(R"({"state":"ON","effect":"unknown"})") == -1);
    assert(Command("{") == -1);
}
