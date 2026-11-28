#pragma once

#include "rf_learning.h"
#include <functional>
#include <string>

namespace curtain {
struct CaptureResult {
    std::vector<int> pulses;
    CaptureProgress progress;
    std::string error;
};

CaptureResult LearnRf(int gpio, int seconds, int gap_us,
                      const std::function<void(CaptureProgress)>& progress,
                      bool raw_capture = false);
}  // namespace curtain
