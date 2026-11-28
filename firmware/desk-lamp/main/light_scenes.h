#pragma once

#include <array>
#include <cstdint>

namespace LightScenes {
// Numeric values are part of the HTTP and USB protocol.
enum class Mode { Off, White, Warm, Rainbow, Flash, Music, Reading, Breathe, Comet, Sunrise, Sleep, Focus };
using Color = std::array<unsigned, 3>;
constexpr Color kReading = {160, 125, 85};
constexpr int kMinute = 60'000;
constexpr int kSunriseMs = 10 * kMinute;
constexpr int kSleepMs = 15 * kMinute;
constexpr int kWorkMs = 25 * kMinute;
constexpr int kBreakMs = 5 * kMinute;

inline Mode ActiveMode(Mode mode, int64_t elapsed) {
    if (mode == Mode::Sunrise && elapsed >= kSunriseMs) return Mode::Reading;
    if (mode == Mode::Sleep && elapsed >= kSleepMs) return Mode::Off;
    if (mode == Mode::Focus && elapsed >= kWorkMs + kBreakMs) return Mode::Off;
    return mode;
}

// Called only for scenes that are still active at elapsed milliseconds.
inline Color ScenePixel(Mode mode, int64_t elapsed, unsigned index, unsigned count) {
    switch (mode) {
        case Mode::Reading:
            return kReading;
        case Mode::Breathe: {
            const unsigned phase = elapsed % 6000;
            const unsigned ramp = phase <= 3000 ? phase : 6000 - phase;
            const unsigned glow = ramp * ramp / 100000;
            return {4 + glow, 2 + glow / 2, 1 + glow / 8};
        }
        case Mode::Comet: {
            const unsigned head = (elapsed / 80) % count;
            const unsigned behind = (head + count - index) % count;
            const unsigned tail = behind < 8 ? 8 - behind : 0;
            return {tail * tail, 2 * tail * tail, 3 * tail * tail};
        }
        case Mode::Sunrise: {
            constexpr Color start = {3, 0, 0};
            Color color{};
            for (unsigned i = 0; i < color.size(); ++i) {
                color[i] = start[i] + (kReading[i] - start[i]) * elapsed / kSunriseMs;
            }
            return color;
        }
        case Mode::Sleep: {
            const auto remaining = kSleepMs - elapsed;
            return {1u + static_cast<unsigned>(59 * remaining / kSleepMs),
                    static_cast<unsigned>(28 * remaining / kSleepMs),
                    static_cast<unsigned>(6 * remaining / kSleepMs)};
        }
        case Mode::Focus: {
            const bool working = elapsed < kWorkMs;
            const int64_t progress = working ? elapsed : elapsed - kWorkMs;
            const int duration = working ? kWorkMs : kBreakMs;
            if (index < progress * count / duration) return {};
            return working ? Color{95, 62, 22} : Color{8, 60, 42};
        }
        default:
            return {};
    }
}
}  // namespace LightScenes
