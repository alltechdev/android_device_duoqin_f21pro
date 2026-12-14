// SPDX-License-Identifier: Apache-2.0
#include <android-base/file.h>
#include <string>
#include <string_view>

namespace android::base {
// The Android 11 libsysenv ABI passes a string reference on both architectures.
std::string Basename(const std::string& path) {
    return Basename(std::string_view(path));
}
}  // namespace android::base
