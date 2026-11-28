#include "board_indicator.h"

#include <cyeam_s3_cam.h>
#include <led_strip.h>
#include <mutex>

namespace BoardIndicator {
namespace {
struct Color {
    const char* name;
    unsigned red, green, blue;
};
constexpr Color purple{"purple", 16, 0, 16}, yellow{"yellow", 18, 12, 0};
constexpr Color cyan{"cyan", 0, 12, 12}, red{"red", 18, 0, 0};
constexpr Color blue{"blue", 0, 0, 18}, green{"green", 0, 18, 0};

std::mutex mutex;
led_strip_handle_t strip = nullptr;
Network network = Network::Booting;
Voice voice = Voice::Idle;
const Color* displayed = nullptr;

const Color& SelectedColor() {
    if (voice == Voice::AwaitingHost) return blue;
    if (voice == Voice::Recording) return green;
    switch (network) {
        case Network::Booting: return purple;
        case Network::Connecting: return yellow;
        case Network::Online: return cyan;
        case Network::Error: return red;
    }
    return red;
}

void RefreshLocked() {
    const auto& color = SelectedColor();
    if (!strip || displayed == &color) return;
    if (led_strip_set_pixel(strip, 0, color.red, color.green, color.blue) == ESP_OK &&
        led_strip_refresh(strip) == ESP_OK) displayed = &color;
    else displayed = nullptr;
}
}

void Start() {
    std::lock_guard lock(mutex);
    led_strip_config_t config = {};
    config.strip_gpio_num = cyeam::s3_cam::kOnboardRgbLed;
    config.max_leds = 1;
    config.color_component_format = LED_STRIP_COLOR_COMPONENT_FMT_GRB;
    config.led_model = LED_MODEL_WS2812;
    led_strip_rmt_config_t rmt = {};
    rmt.resolution_hz = 10'000'000;
    if (led_strip_new_rmt_device(&config, &rmt, &strip) == ESP_OK) RefreshLocked();
}

void SetNetwork(Network state) {
    std::lock_guard lock(mutex);
    network = state;
    RefreshLocked();
}

void SetVoice(Voice state) {
    std::lock_guard lock(mutex);
    voice = state;
    RefreshLocked();
}

const char* ColorName() {
    std::lock_guard lock(mutex);
    return displayed ? displayed->name : "unavailable";
}
}
