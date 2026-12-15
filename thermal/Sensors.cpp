// SPDX-License-Identifier: Apache-2.0
#include "Sensors.h"

#include <charconv>
#include <dirent.h>
#include <fstream>
#include <memory>

namespace f21 {
namespace {
std::string line(const std::string& path) {
    std::ifstream stream(path);
    std::string text;
    std::getline(stream, text);
    return text;
}

std::string find(const std::string& parent, const std::string& prefix, const char* attribute,
                 const char* expected) {
    std::unique_ptr<DIR, int (*)(DIR*)> entries(opendir(parent.c_str()), closedir);
    if (!entries) return {};
    std::string found;
    while (auto* entry = readdir(entries.get())) {
        std::string name(entry->d_name);
        if (name.compare(0, prefix.size(), prefix) != 0) continue;
        auto path = parent + "/" + name;
        if (line(path + "/" + attribute) != expected) continue;
        if (!found.empty()) return {};
        found = path;
    }
    return found;
}
}  // namespace

std::optional<int> readValue(const std::string& path) {
    auto text = line(path);
    int value;
    const auto* end = text.data() + text.size();
    auto result = std::from_chars(text.data(), end, value);
    if (result.ec != std::errc{} || result.ptr != end) return std::nullopt;
    return value;
}

std::optional<Inputs> discover(const std::string& sys) {
    Inputs inputs;
    auto thermal = sys + "/devices/virtual/thermal";
    auto die = find(sys + "/devices/platform/1100b000.thermal-sensor/hwmon", "hwmon",
                    "name", "mt6761");
    if (die.empty() || line(die + "/temp1_label") != "CPU" ||
        line(die + "/temp2_label") != "GPU") return std::nullopt;

    for (size_t i = 0; i < sensors.size(); ++i) {
        const auto& sensor = sensors[i];
        auto path = i < 2 ? die : find(thermal, "thermal_zone", "type", sensor.zone);
        if (path.empty()) return std::nullopt;
        inputs.temperatures[i] = path + "/" + sensor.input;
    }
    auto gpu = find(thermal, "cooling_device", "type", "mt6761-gpu");
    if (gpu.empty() || readValue(gpu + "/max_state") != 2) return std::nullopt;
    inputs.gpuCooling = gpu + "/cur_state";
    return inputs;
}
}  // namespace f21
