// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "control.h"

namespace f21 {

class Emmc final : public Storage {
  public:
    explicit Emmc(bool modify);
    ~Emmc() override;
    Emmc(const Emmc&) = delete;
    Emmc& operator=(const Emmc&) = delete;

    bool read(State* state) override;
    bool writeControl(const Control& before, const Control& after) override;
    bool writeSnapshot(const Snapshot& before, const Snapshot& after) override;
    bool selectRegion(uint8_t before, uint8_t after) override;

  private:
    const bool modify_;
    int misc_ = -1;
    int card_ = -1;
    bool ready_ = false;
};

}  // namespace f21
