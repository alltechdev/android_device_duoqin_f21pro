// SPDX-License-Identifier: Apache-2.0
#include "emmc.h"

#include <aidl/android/hardware/boot/BnBootControl.h>
#include <android/binder_manager.h>
#include <android/binder_process.h>
#include <sys/system_properties.h>

#include <cstdlib>
#include <mutex>
#include <string>

namespace {
using aidl::android::hardware::boot::BnBootControl;
using aidl::android::hardware::boot::MergeStatus;
using ndk::ScopedAStatus;

static_assert(int(MergeStatus::NONE) == int(f21::Merge::None));
static_assert(int(MergeStatus::UNKNOWN) == int(f21::Merge::Unknown));
static_assert(int(MergeStatus::SNAPSHOTTED) == int(f21::Merge::Snapshotted));
static_assert(int(MergeStatus::MERGING) == int(f21::Merge::Merging));
static_assert(int(MergeStatus::CANCELLED) == int(f21::Merge::Cancelled));

class Service final : public BnBootControl {
  public:
    explicit Service(int running) : running_(running) {}

    ScopedAStatus getNumberSlots(int32_t* count) override {
        *count = 2;
        return ScopedAStatus::ok();
    }

    ScopedAStatus getCurrentSlot(int32_t* slot) override {
        *slot = running_;
        return ScopedAStatus::ok();
    }

    ScopedAStatus getSuffix(int32_t slot, std::string* suffix) override {
        *suffix = slot == 0 ? "_a" : slot == 1 ? "_b" : "";
        return ScopedAStatus::ok();
    }

    ScopedAStatus getActiveBootSlot(int32_t* slot) override {
        auto state = inspect();
        if (!state) return error();
        auto active = state->active();
        if (!active) return error();
        *slot = *active;
        return ScopedAStatus::ok();
    }

    ScopedAStatus isSlotBootable(int32_t slot, bool* value) override {
        if (!f21::validSlot(slot)) return error(INVALID_SLOT);
        auto state = inspect();
        if (!state) return error();
        *value = state->bootable(slot);
        return ScopedAStatus::ok();
    }

    ScopedAStatus isSlotMarkedSuccessful(int32_t slot, bool* value) override {
        if (!f21::validSlot(slot)) return error(INVALID_SLOT);
        auto state = inspect();
        if (!state) return error();
        *value = state->successful(slot);
        return ScopedAStatus::ok();
    }

    ScopedAStatus getSnapshotMergeStatus(MergeStatus* value) override {
        auto state = inspect();
        if (!state) return error();
        *value = static_cast<MergeStatus>(state->mergeStatus(running_));
        return ScopedAStatus::ok();
    }

    ScopedAStatus markBootSuccessful() override {
        return modify(&f21::BootControl::markSuccessful);
    }

    ScopedAStatus setActiveBootSlot(int32_t slot) override {
        if (!f21::validSlot(slot)) return error(INVALID_SLOT);
        return modify(&f21::BootControl::setActive, slot);
    }

    ScopedAStatus setSlotAsUnbootable(int32_t slot) override {
        if (!f21::validSlot(slot)) return error(INVALID_SLOT);
        return modify(&f21::BootControl::setUnbootable, slot);
    }

    ScopedAStatus setSnapshotMergeStatus(MergeStatus status) override {
        return modify(&f21::BootControl::setMergeStatus, static_cast<f21::Merge>(status));
    }

  private:
    static ScopedAStatus error(int code = COMMAND_FAILED) {
        return ScopedAStatus::fromServiceSpecificError(code);
    }

    std::optional<f21::State> inspect() {
        std::lock_guard guard(mutex_);
        f21::Emmc storage(false);
        return f21::BootControl(storage, running_).inspect();
    }

    template <typename Method, typename... Args>
    ScopedAStatus modify(Method method, Args... args) {
        std::lock_guard guard(mutex_);
        f21::Emmc storage(true);
        f21::BootControl control(storage, running_);
        return (control.*method)(args...) ? ScopedAStatus::ok() : error();
    }

    const int running_;
    std::mutex mutex_;
};
}  // namespace

int main() {
    char suffix[PROP_VALUE_MAX]{};
    if (__system_property_get("ro.boot.slot_suffix", suffix) != 2 || suffix[0] != '_' ||
        (suffix[1] != 'a' && suffix[1] != 'b')) return EXIT_FAILURE;
    ABinderProcess_setThreadPoolMaxThreadCount(0);
    auto service = ndk::SharedRefBase::make<Service>(suffix[1] - 'a');
    const std::string name = std::string(Service::descriptor) + "/default";
    if (AServiceManager_addService(service->asBinder().get(), name.c_str()) != STATUS_OK)
        return EXIT_FAILURE;
    ABinderProcess_joinThreadPool();
    return EXIT_FAILURE;
}
