// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <string_view>

namespace f21::sensors {

// The F21 CM4 driver starts with length 2. The service sets length 32
// only after selecting every channel, and clears the mask before restoring 2.
inline bool recoverable(std::string_view length, std::string_view enabled,
                        unsigned selected, unsigned fields) {
    if ((fields != 2 && fields != 3) || selected > fields) return false;
    if (enabled == "1") return length == "32" && selected == fields;
    return enabled == "0" && (length == "2" || length == "32");
}

}  // namespace f21::sensors
