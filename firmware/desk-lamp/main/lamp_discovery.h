#pragma once

#include <array>
#include <string>
#include <string_view>

namespace LampDiscovery {
inline constexpr std::array<const char*, 12> kEffects{
    "", "白灯", "夜灯", "流动彩虹", "彩虹闪烁", "音乐律动", "阅读", "暖色呼吸", "蓝色彗星", "日出", "睡眠渐暗", "番茄钟"
};

std::string State(int mode);
int Command(std::string_view payload);
struct Message { std::string topic, payload; };
std::array<Message, 8> Config(const std::string& id, std::string_view ip = {});
}
