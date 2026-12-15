// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <array>
#include <cmath>
#include <optional>
#include <string>

namespace f21 {

// F21 MT6761 thermal HAL 2.0 hot thresholds. The kernel reports millidegrees.
// PA has a separate modem policy but no Android severity thresholds.
struct Sensor {
    const char* zone;
    const char* label;
    float severe;
    float shutdown;
    const char* input = "temp";
};

inline constexpr std::array<Sensor, 5> sensors{{
        {"mt6761", "CPU", 85, 117, "temp1_input"},
        {"mt6761", "GPU", 85, 117, "temp2_input"},
        {"mt6357-gauge", "BATTERY", 50, 60},
        {"ap-thermal", "SKIN", 50, 90},
        {"pa-thermal", "POWER_AMPLIFIER", NAN, NAN},
}};

struct Inputs {
    std::array<std::string, sensors.size()> temperatures;
    std::string gpuCooling;
};

std::optional<Inputs> discover(const std::string& sys = "/sys");
std::optional<int> readValue(const std::string& path);

}  // namespace f21
