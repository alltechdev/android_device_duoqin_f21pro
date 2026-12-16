// SPDX-License-Identifier: Apache-2.0
// F21 Pro configuration for AOSP's libhealth_aidl_impl.
#include <android/binder_interface_utils.h>
#include <health-impl/ChargerUtils.h>
#include <health/utils.h>
#include <utils/String8.h>

#include <memory>
#include <string_view>
#include <utility>

namespace health = aidl::android::hardware::health;

int main(int argc, char** argv) {
    auto settings = std::make_unique<healthd_config>();
    android::hardware::health::InitHealthdConfig(settings.get());

    // CAR is a signed delta. HealthInfo requires remaining charge in microamp-hours.
    settings->batteryChargeCounterPath =
            android::String8("/sys/class/power_supply/mt6357-gauge/charge_now");

    auto service = ndk::SharedRefBase::make<health::Health>("default", std::move(settings));
    if (argc > 1 && std::string_view(argv[1]) == "--charger") {
        auto callbacks = std::make_shared<health::charger::ChargerCallback>(service);
        return health::charger::ChargerModeMain(service, callbacks);
    }

    auto loop = std::make_shared<health::HalHealthLoop>(service, service);
    return loop->StartLoop();
}
