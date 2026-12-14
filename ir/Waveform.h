// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace f21 {

struct Carrier {
    int32_t hz;
    uint32_t spiHz;
    int32_t periodUs;
};

// Measured from both ABIs of the F21 USA Android 11 consumer IR HAL.
inline constexpr Carrier carriers[] = {
    {30000, 255000, 33}, {33000, 280000, 30}, {36000, 306000, 28},
    {38000, 323000, 26}, {40000, 340000, 25}, {56000, 476000, 18},
};

inline std::vector<uint8_t> encode(const Carrier& carrier, const std::vector<int32_t>& pattern) {
    constexpr unsigned maxBytes = 32768;
    std::vector<uint8_t> bytes;
    bool mark = true;
    for (int32_t us : pattern) {
        if (us <= 0) return {};
        const unsigned count = us / carrier.periodUs;
        if (count > maxBytes - bytes.size()) return {};
        bytes.insert(bytes.end(), count, mark ? 0xe0 : 0);
        mark = !mark;
    }
    bytes.resize((bytes.size() + 3) & ~std::size_t{3}, 0);
    return bytes;
}

}  // namespace f21
