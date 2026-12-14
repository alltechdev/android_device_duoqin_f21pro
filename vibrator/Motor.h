// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <cstdint>

namespace f21 {

// Calls are serialized by the service's single Binder thread.
class Motor final {
  public:
    Motor() = default;
    ~Motor();
    Motor(const Motor&) = delete;
    Motor& operator=(const Motor&) = delete;

    int on(int32_t timeoutMs);
    int off();

  private:
    int disconnect(int error);
    int fd_ = -1;
    int effect_ = -1;
};

}  // namespace f21
