#include "boot_diag.h"

#include <algorithm>
#include <cstring>
#include <esp_system.h>
#include <esp_timer.h>
#include <mutex>
#include <nvs.h>
#include <stdexcept>

namespace {
constexpr const char* kNvsNamespace = "boot_diag";
constexpr const char* kNvsKey = "ring";
constexpr uint32_t kMagic = 0x42444947;  // "BDIG"
constexpr size_t kMaxEntries = 10;

struct Entry {
    uint32_t boot_id;
    uint8_t reset_reason;
    uint8_t last_stage;
    uint16_t reserved;
    uint32_t uptime_ms;
    char note[24];
};

struct Ring {
    uint32_t magic;
    uint32_t boot_count;
    uint8_t head;
    uint8_t count;
    uint8_t reserved[2];
    Entry entries[kMaxEntries];
};

std::mutex diag_mutex;
Ring cached_ring = {};
bool ring_loaded = false;
size_t current_index = 0;

const char* ResetReasonName(uint8_t reason) {
    switch (static_cast<esp_reset_reason_t>(reason)) {
        case ESP_RST_UNKNOWN: return "UNKNOWN";
        case ESP_RST_POWERON: return "POWERON";
        case ESP_RST_EXT: return "EXT";
        case ESP_RST_SW: return "SW";
        case ESP_RST_PANIC: return "PANIC";
        case ESP_RST_INT_WDT: return "INT_WDT";
        case ESP_RST_TASK_WDT: return "TASK_WDT";
        case ESP_RST_WDT: return "WDT";
        case ESP_RST_DEEPSLEEP: return "DEEPSLEEP";
        case ESP_RST_BROWNOUT: return "BROWNOUT";
        case ESP_RST_SDIO: return "SDIO";
        case ESP_RST_USB: return "USB";
        case ESP_RST_JTAG: return "JTAG";
        case ESP_RST_EFUSE: return "EFUSE";
        case ESP_RST_PWR_GLITCH: return "PWR_GLITCH";
        case ESP_RST_CPU_LOCKUP: return "CPU_LOCKUP";
        default: return "OTHER";
    }
}

const char* StageName(uint8_t stage) {
    switch (static_cast<BootDiag::Stage>(stage)) {
        case BootDiag::Stage::Boot: return "boot";
        case BootDiag::Stage::SerialReady: return "serial_ready";
        case BootDiag::Stage::VoiceStarted: return "voice_started";
        case BootDiag::Stage::LightStarted: return "light_started";
        case BootDiag::Stage::NetworkStart: return "network_start";
        case BootDiag::Stage::NetworkOnline: return "network_online";
        case BootDiag::Stage::NetworkError: return "network_error";
        default: return "unknown";
    }
}

void LoadLocked() {
    if (ring_loaded) return;
    nvs_handle_t handle;
    if (nvs_open(kNvsNamespace, NVS_READONLY, &handle) == ESP_OK) {
        size_t size = sizeof(Ring);
        Ring loaded = {};
        if (nvs_get_blob(handle, kNvsKey, &loaded, &size) == ESP_OK &&
            size == sizeof(Ring) && loaded.magic == kMagic &&
            loaded.head < kMaxEntries && loaded.count <= kMaxEntries) {
            cached_ring = loaded;
        }
        nvs_close(handle);
    }
    if (cached_ring.magic != kMagic) {
        cached_ring = {};
        cached_ring.magic = kMagic;
    }
    ring_loaded = true;
}

void SaveLocked() {
    nvs_handle_t handle;
    if (nvs_open(kNvsNamespace, NVS_READWRITE, &handle) != ESP_OK) return;
    if (nvs_set_blob(handle, kNvsKey, &cached_ring, sizeof(Ring)) == ESP_OK) {
        nvs_commit(handle);
    }
    nvs_close(handle);
}
}

namespace BootDiag {
void RecordBoot() {
    std::lock_guard<std::mutex> lock(diag_mutex);
    LoadLocked();
    ++cached_ring.boot_count;
    current_index = cached_ring.head;
    auto& entry = cached_ring.entries[current_index];
    entry = {};
    entry.boot_id = cached_ring.boot_count;
    entry.reset_reason = static_cast<uint8_t>(esp_reset_reason());
    entry.last_stage = static_cast<uint8_t>(Stage::Boot);
    entry.uptime_ms = static_cast<uint32_t>(esp_timer_get_time() / 1000);
    cached_ring.head = static_cast<uint8_t>((cached_ring.head + 1) % kMaxEntries);
    if (cached_ring.count < kMaxEntries) ++cached_ring.count;
    SaveLocked();
}

void SetStage(Stage stage, const char* note) {
    std::lock_guard<std::mutex> lock(diag_mutex);
    if (!ring_loaded || cached_ring.count == 0) return;
    auto& entry = cached_ring.entries[current_index];
    const auto next_stage = static_cast<uint8_t>(stage);
    const bool has_note = note && note[0] != '\0';
    if (entry.last_stage == next_stage && !has_note) return;
    entry.last_stage = next_stage;
    entry.uptime_ms = static_cast<uint32_t>(esp_timer_get_time() / 1000);
    if (has_note) {
        std::strncpy(entry.note, note, sizeof(entry.note) - 1);
        entry.note[sizeof(entry.note) - 1] = '\0';
    }
    SaveLocked();
}
}

cJSON* HandleDiagCommand(const std::string& method, const cJSON*) {
    if (method == "diag.boot_log") {
        std::lock_guard<std::mutex> lock(diag_mutex);
        LoadLocked();
        auto* result = cJSON_CreateObject();
        cJSON_AddNumberToObject(result, "boot_count", cached_ring.boot_count);
        cJSON_AddStringToObject(result, "current_reset_reason",
                                ResetReasonName(static_cast<uint8_t>(esp_reset_reason())));
        auto* entries = cJSON_AddArrayToObject(result, "entries");
        const size_t start = cached_ring.count < kMaxEntries ? 0 : cached_ring.head;
        for (size_t i = 0; i < cached_ring.count; ++i) {
            const auto& entry = cached_ring.entries[(start + i) % kMaxEntries];
            auto* item = cJSON_CreateObject();
            cJSON_AddNumberToObject(item, "boot_id", entry.boot_id);
            cJSON_AddStringToObject(item, "reset_reason", ResetReasonName(entry.reset_reason));
            cJSON_AddNumberToObject(item, "reset_reason_code", entry.reset_reason);
            cJSON_AddStringToObject(item, "last_stage", StageName(entry.last_stage));
            cJSON_AddNumberToObject(item, "uptime_ms", entry.uptime_ms);
            if (entry.note[0] != '\0') cJSON_AddStringToObject(item, "note", entry.note);
            cJSON_AddItemToArray(entries, item);
        }
        return result;
    }
    if (method == "diag.clear_boot_log") {
        std::lock_guard<std::mutex> lock(diag_mutex);
        cached_ring = {};
        cached_ring.magic = kMagic;
        ring_loaded = true;
        current_index = 0;
        nvs_handle_t handle;
        if (nvs_open(kNvsNamespace, NVS_READWRITE, &handle) == ESP_OK) {
            nvs_erase_all(handle);
            nvs_commit(handle);
            nvs_close(handle);
        }
        auto* result = cJSON_CreateObject();
        cJSON_AddBoolToObject(result, "cleared", true);
        return result;
    }
    throw std::runtime_error("Unknown diag command");
}
