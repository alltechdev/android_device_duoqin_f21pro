// SPDX-License-Identifier: Apache-2.0

#include <linux/input.h>

#include "recovery_ui/device.h"
#include "recovery_ui/screen_ui.h"

namespace {

class F21Device final : public Device {
 public:
  F21Device() : Device(new ScreenRecoveryUI) {}

  int HandleMenuKey(int key, bool visible) override {
    // Recovery reads the keypad directly, before Android applies mtk-kpd.kl.
    return Device::HandleMenuKey(key == KEY_OK ? KEY_ENTER : key, visible);
  }
};

}  // namespace

Device* make_device() {
  return new F21Device;
}
