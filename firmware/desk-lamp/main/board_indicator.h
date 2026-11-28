#pragma once

namespace BoardIndicator {
enum class Network { Booting, Connecting, Online, Error };
enum class Voice { Idle, AwaitingHost, Recording };

void Start();
void SetNetwork(Network state);
void SetVoice(Voice state);
const char* ColorName();
}
