#include "../main/light_scenes.h"
#include <cassert>

using namespace LightScenes;

int main() {
    constexpr unsigned count = 35;
    assert(ActiveMode(Mode::Sunrise, kSunriseMs - 1) == Mode::Sunrise);
    assert(ActiveMode(Mode::Sunrise, kSunriseMs) == Mode::Reading);
    assert(ActiveMode(Mode::Sleep, kSleepMs - 1) == Mode::Sleep);
    assert(ActiveMode(Mode::Sleep, kSleepMs) == Mode::Off);
    assert(ActiveMode(Mode::Focus, kWorkMs) == Mode::Focus);
    assert(ActiveMode(Mode::Focus, kWorkMs + kBreakMs) == Mode::Off);

    Color sunrise{};
    Color sleep{255, 255, 255};
    for (int t = 0; t < kSleepMs; t += 1000) {
        if (t < kSunriseMs) {
            const Color next = ScenePixel(Mode::Sunrise, t, 0, count);
            for (unsigned c = 0; c < 3; ++c) assert(sunrise[c] <= next[c] && next[c] <= kReading[c]);
            sunrise = next;
        }
        const Color next = ScenePixel(Mode::Sleep, t, 0, count);
        for (unsigned c = 0; c < 3; ++c) assert(next[c] <= sleep[c]);
        sleep = next;
    }

    const auto focus = [](int t, unsigned i) { return ScenePixel(Mode::Focus, t, i, count); };
    assert(focus(kWorkMs - 1, count - 2) == Color{});
    assert(focus(kWorkMs - 1, count - 1)[0] > 0);
    assert(focus(kWorkMs, 0)[1] > focus(kWorkMs, 0)[0]);
    assert(focus(kWorkMs + kBreakMs - 1, count - 2) == Color{});
    assert(focus(kWorkMs + kBreakMs - 1, count - 1)[1] > 0);

    assert(ScenePixel(Mode::Comet, 0, count - 1, count)[2] > 0);
    assert(ScenePixel(Mode::Comet, 0, 1, count) == Color{});
    assert(ScenePixel(Mode::Comet, 80, 1, count) == ScenePixel(Mode::Comet, 0, 0, count));
    assert(ScenePixel(Mode::Breathe, 3000, 0, count)[0] > ScenePixel(Mode::Breathe, 0, 0, count)[0]);
    assert(ScenePixel(Mode::Breathe, 6000, 0, count) == ScenePixel(Mode::Breathe, 0, 0, count));
}
