// SPDX-License-Identifier: Apache-2.0
#include "Sensors.h"

#include <aidl/android/hardware/thermal/BnThermal.h>
#include <android/binder_manager.h>
#include <android/binder_process.h>
#include <android/log.h>

#include <algorithm>
#include <chrono>
#include <map>
#include <mutex>
#include <thread>

namespace f21 {
using namespace aidl::android::hardware::thermal;
using Status = ndk::ScopedAStatus;
using Severity = ThrottlingSeverity;
using Type = TemperatureType;

constexpr std::array<Type, sensors.size()> types = {
        Type::CPU, Type::GPU, Type::BATTERY, Type::SKIN, Type::POWER_AMPLIFIER};

Status invalid(const char* message) {
    return Status::fromExceptionCodeWithMessage(EX_ILLEGAL_ARGUMENT, message);
}

template <typename Callback, typename Filter>
class Listeners {
    using Ptr = std::shared_ptr<Callback>;
    struct Entry {
        Ptr callback;
        std::optional<Filter> filter;
        std::map<Filter, int64_t> observed;
    };
    std::mutex lock_;
    std::vector<Entry> entries_;

    auto lookup(const Ptr& callback) {
        return std::find_if(entries_.begin(), entries_.end(), [&](const Entry& e) {
            return e.callback->asBinder().get() == callback->asBinder().get();
        });
    }

  public:
    Status add(const Ptr& callback, std::optional<Filter> filter) {
        if (!callback) return invalid("Null callback");
        std::lock_guard guard(lock_);
        if (lookup(callback) != entries_.end()) return invalid("Already registered");
        entries_.push_back({callback, filter, {}});
        return Status::ok();
    }

    Status remove(const Ptr& callback) {
        if (!callback) return invalid("Null callback");
        std::lock_guard guard(lock_);
        auto it = lookup(callback);
        if (it == entries_.end()) return invalid("Unknown callback");
        entries_.erase(it);
        return Status::ok();
    }

    template <typename Notify>
    void update(Filter type, int64_t value, Notify notify) {
        std::vector<Ptr> pending;
        {
            std::lock_guard guard(lock_);
            for (auto& e : entries_) {
                if (e.filter && *e.filter != type) continue;
                auto it = e.observed.find(type);
                if (it != e.observed.end() && it->second == value) continue;
                e.observed[type] = value;
                pending.push_back(e.callback);
            }
        }
        for (const auto& callback : pending) {
            if (notify(callback).getStatus() == STATUS_DEAD_OBJECT) (void)remove(callback);
        }
    }
};

class Thermal final : public BnThermal {
    std::mutex inputsLock_;
    std::optional<Inputs> inputs_;
    std::array<Severity, sensors.size()> last_{};

    static Status unavailable() {
        return Status::fromExceptionCodeWithMessage(EX_ILLEGAL_STATE, "Thermal inputs not ready");
    }

    Listeners<IThermalChangedCallback, Type> thermal_;
    Listeners<ICoolingDeviceChangedCallback, CoolingType> cooling_;

    Status temperatures(std::optional<Type> type, std::vector<Temperature>* out) {
        out->clear();
        std::lock_guard guard(inputsLock_);
        if (!inputs_) return unavailable();
        for (size_t i = 0; i < sensors.size(); ++i) {
            if (type && *type != types[i]) continue;
            auto raw = readValue(inputs_->temperatures[i]);
            Temperature t;
            t.name = sensors[i].label;
            t.type = types[i];
            // AIDL requires stable sensor ordering even when a reading is unavailable.
            t.value = raw ? *raw / 1000.0f : NAN;
            if (raw) {
                last_[i] = t.value >= sensors[i].shutdown ? Severity::SHUTDOWN
                        : t.value >= sensors[i].severe ? Severity::SEVERE : Severity::NONE;
            }
            t.throttlingStatus = last_[i];
            out->push_back(t);
        }
        return Status::ok();
    }

    Status thresholds(std::optional<Type> type, std::vector<TemperatureThreshold>* out) const {
        out->clear();
        constexpr size_t levels = static_cast<size_t>(Severity::SHUTDOWN) + 1;
        for (size_t i = 0; i < sensors.size(); ++i) {
            if (type && *type != types[i]) continue;
            TemperatureThreshold t;
            t.name = sensors[i].label;
            t.type = types[i];
            t.hotThrottlingThresholds.assign(levels, NAN);
            t.coldThrottlingThresholds.assign(levels, NAN);
            t.hotThrottlingThresholds[static_cast<size_t>(Severity::SEVERE)] = sensors[i].severe;
            t.hotThrottlingThresholds[static_cast<size_t>(Severity::SHUTDOWN)] = sensors[i].shutdown;
            out->push_back(t);
        }
        return Status::ok();
    }

  public:

    Status getTemperatures(std::vector<Temperature>* out) override {
        return temperatures({}, out);
    }
    Status getTemperaturesWithType(Type type, std::vector<Temperature>* out) override {
        return temperatures(type, out);
    }
    Status getTemperatureThresholds(std::vector<TemperatureThreshold>* out) override {
        return thresholds({}, out);
    }
    Status getTemperatureThresholdsWithType(Type type, std::vector<TemperatureThreshold>* out) override {
        return thresholds(type, out);
    }
    Status getCoolingDevices(std::vector<CoolingDevice>* out) override {
        return getCoolingDevicesWithType(CoolingType::GPU, out);
    }
    Status getCoolingDevicesWithType(CoolingType type, std::vector<CoolingDevice>* out) override {
        out->clear();
        if (type != CoolingType::GPU) return Status::ok();
        std::lock_guard guard(inputsLock_);
        if (!inputs_) return unavailable();
        auto state = readValue(inputs_->gpuCooling);
        if (!state || *state < 0 || *state > 2) {
            return Status::fromExceptionCodeWithMessage(EX_ILLEGAL_STATE, "Invalid GPU state");
        }
        CoolingDevice gpu;
        gpu.type = type;
        gpu.name = "mt6761-gpu";
        gpu.value = *state;
        out->push_back(gpu);
        return Status::ok();
    }

    Status registerThermalChangedCallback(const std::shared_ptr<IThermalChangedCallback>& cb) override {
        return thermal_.add(cb, {});
    }
    Status registerThermalChangedCallbackWithType(
            const std::shared_ptr<IThermalChangedCallback>& cb, Type type) override {
        return thermal_.add(cb, type);
    }
    Status unregisterThermalChangedCallback(const std::shared_ptr<IThermalChangedCallback>& cb) override {
        return thermal_.remove(cb);
    }
    Status registerCoolingDeviceChangedCallbackWithType(
            const std::shared_ptr<ICoolingDeviceChangedCallback>& cb, CoolingType type) override {
        return cooling_.add(cb, type);
    }
    Status unregisterCoolingDeviceChangedCallback(
            const std::shared_ptr<ICoolingDeviceChangedCallback>& cb) override {
        return cooling_.remove(cb);
    }
    Status forecastSkinTemperature(int32_t seconds, float*) override {
        if (seconds < 0) return invalid("Negative forecast interval");
        return Status::fromExceptionCodeWithMessage(EX_UNSUPPORTED_OPERATION, "No calibrated forecast");
    }

    void monitor() {
        for (unsigned attempts = 0;; ++attempts) {
            {
                std::lock_guard guard(inputsLock_);
                if (!inputs_) {
                    inputs_ = discover();
                    if (!inputs_ && attempts % 60 == 0) {
                        __android_log_print(ANDROID_LOG_WARN, "F21Thermal", "Waiting for inputs");
                    }
                }
            }
            std::vector<Temperature> readings;
            if (temperatures({}, &readings).isOk()) {
                for (const auto& t : readings) {
                    if (!std::isfinite(t.value)) continue;
                    thermal_.update(t.type, static_cast<int64_t>(t.throttlingStatus),
                                    [&](const auto& cb) { return cb->notifyThrottling(t); });
                }
            }
            std::vector<CoolingDevice> states;
            if (getCoolingDevices(&states).isOk()) {
                cooling_.update(CoolingType::GPU, states.front().value, [&](const auto& cb) {
                    return cb->notifyCoolingDeviceChanged(states.front());
                });
            }
            std::this_thread::sleep_for(std::chrono::seconds(1));
        }
    }
};
}  // namespace f21

int main() {
    ABinderProcess_setThreadPoolMaxThreadCount(3);
    auto service = ndk::SharedRefBase::make<f21::Thermal>();
    std::string name = std::string(f21::Thermal::descriptor) + "/default";
    if (AServiceManager_addService(service->asBinder().get(), name.c_str()) != STATUS_OK) return 1;
    ABinderProcess_startThreadPool();
    service->monitor();
}
