// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "Scan.h"

#include <string>
#include <vector>

namespace f21::sensors {

// Owned by the event thread. The device number can vary with probe order.
class Iio {
  public:
    explicit Iio(Channel channel) : channel_(channel), filter_(channel) {}
    ~Iio();
    Iio(const Iio&) = delete;
    Iio& operator=(const Iio&) = delete;

    // Only the Android service may reclaim its interrupted CM4 capture.
    bool recoverServiceBuffer();
    bool start();
    bool stop();
    int fd() const { return fd_; }
    // The hub provides no measurement timestamp for this current level.
    std::optional<int32_t> lightLevel() const;
    std::optional<Sample> initialLight();
    bool readAvailable(std::vector<Sample>& events);

  private:
    bool discover();
    bool configure(bool recovery);
    const Channel channel_;
    OnChange filter_;
    std::string path_;
    std::string device_;
    std::string originalLength_;
    std::vector<std::string> enabled_;
    bool active_ = false;
    int fd_ = -1;
};

}  // namespace f21::sensors
