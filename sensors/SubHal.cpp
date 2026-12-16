// SPDX-License-Identifier: Apache-2.0
#include "Iio.h"

#include <V2_1/SubHal.h>
#include <log/log.h>
#include <poll.h>
#include <sys/eventfd.h>
#include <unistd.h>

#include <algorithm>
#include <future>
#include <mutex>
#include <thread>

namespace f21::sensors {
using namespace android::hardware;
using namespace android::hardware::sensors::V2_1;
using namespace android::hardware::sensors::V2_1::implementation;
using namespace android::hardware::sensors::V1_0;
using android::sp;
using Info = android::hardware::sensors::V2_1::SensorInfo;
using Report = android::hardware::sensors::V2_1::Event;
using Type = android::hardware::sensors::V2_1::SensorType;

static Info describe(bool wake) {
    Info info{};
    info.sensorHandle = wake ? 8 : 5;
    info.name = wake ? "PROXIMITY" : "LIGHT";
    info.vendor = "MTK";
    info.version = 1;
    info.type = wake ? Type::PROXIMITY : Type::LIGHT;
    info.typeAsString = wake ? "android.sensor.proximity" : "android.sensor.light";
    info.maxRange = wake ? 1 : 65535;
    info.resolution = 1;
    info.maxDelay = 1000000;
    info.flags = static_cast<uint32_t>(SensorFlagBits::ON_CHANGE_MODE);
    if (wake) info.flags |= static_cast<uint32_t>(SensorFlagBits::WAKE_UP);
    return info;
}

static int64_t nowNs() {
    timespec t{};
    clock_gettime(CLOCK_BOOTTIME, &t);
    return t.tv_sec * 1000000000LL + t.tv_nsec;
}

struct Input {
    explicit Input(bool wake) : info(describe(wake)),
        io(wake ? Channel::Proximity : Channel::Light) {}
    const Info info;
    Iio io;
    bool active = false;
    bool ready = false;
    int recoveryAttempts = 0;
    int64_t recoveryAt = INT64_MAX;

    void recover() {
        ready = io.recoverServiceBuffer();
        recoveryAt = INT64_MAX;
        if (ready) {
            recoveryAttempts = 0;
        } else if (recoveryAttempts < 6) {
            recoveryAt = nowNs() + (100000000LL << recoveryAttempts++);
        } else {
            ALOGE("CM4 sensor %d unavailable after startup recovery", info.sensorHandle);
        }
    }

    int retries = 0;
    int64_t retryAt = 0;
    int64_t period = 0;
    std::optional<Sample> last;
    std::optional<Sample> pending;

    bool stop() {
        active = false;
        retries = 0;
        last.reset();
        pending.reset();
        return io.stop();
    }
};

class SubHal final : public ISensorsSubHal {
    Input light{false}, proximity{true};
    sp<IHalProxyCallback> callback;
    int wake = eventfd(0, EFD_CLOEXEC);
    std::mutex submit, queue;
    std::function<void()> command;
    bool quitting = false;
    std::thread worker;

    // Only this thread touches IIO and posts events. A completed disable
    // therefore fences earlier reports, even across framework restarts.
    Result run(std::function<Result()> fn) {
        std::lock_guard serial(submit);
        if (wake < 0) return Result::INVALID_OPERATION;
        std::promise<Result> reply;
        auto result = reply.get_future();
        {
            std::lock_guard lock(queue);
            command = [&] { reply.set_value(fn()); };
            if (TEMP_FAILURE_RETRY(eventfd_write(wake, 1)) < 0) {
                command = {};
                return Result::INVALID_OPERATION;
            }
        }
        return result.get();
    }

    Input* find(int handle) {
        if (handle == 5) return &light;
        if (handle == 8) return &proximity;
        return nullptr;
    }

    void post(Input& in, Report event) {
        event.sensorHandle = in.info.sensorHandle;
        callback->postEvents({event}, callback->createScopedWakelock(&in == &proximity));
    }

    void deliver(Input& in, Sample sample) {
        in.pending.reset();
        if (in.last && in.last->value == sample.value) return;
        Report event{};
        event.timestamp = sample.timestampNs;
        event.sensorType = in.info.type;
        event.u.scalar = sample.value;
        post(in, event);
        in.last = sample;
    }

    bool collect(Input& in) {
        std::vector<Sample> samples;
        if (!in.io.readAvailable(samples)) return false;
        for (const auto& s : samples) {
            in.retries = 0;
            if (in.last && s.timestampNs < in.last->timestampNs + in.period)
                in.pending = s;
            else
                deliver(in, s);
        }
        return true;
    }

    void serve() {
        while (!quitting) {
            pollfd fds[] = {{wake, POLLIN, 0}, {light.active ? light.io.fd() : -1, POLLIN, 0},
                            {proximity.active ? proximity.io.fd() : -1, POLLIN, 0}};
            int64_t due = INT64_MAX;
            if (light.retries) due = light.retryAt;
            for (auto* in : {&light, &proximity}) {
                due = std::min(due, in->recoveryAt);
                if (in->pending) due = std::min(due, in->last->timestampNs + in->period);
            }
            int timeout = due == INT64_MAX ? -1 :
                std::max<int64_t>(0, (due - nowNs() + 999999) / 1000000);
            if (TEMP_FAILURE_RETRY(poll(fds, 3, timeout)) < 0) {
                ALOGE("F21 sensor poll failed: %m");
                usleep(100000);
                continue;
            }
            if (fds[0].revents) {
                eventfd_t count;
                if (TEMP_FAILURE_RETRY(eventfd_read(wake, &count)) < 0) continue;
                std::function<void()> job;
                {
                    std::lock_guard lock(queue);
                    job = std::move(command);
                }
                job();
                continue;
            }
            for (auto* in : {&light, &proximity}) {
                if (!in->active && nowNs() >= in->recoveryAt) in->recover();
                short flags = fds[in == &light ? 1 : 2].revents;
                if (flags && (flags != POLLIN || !collect(*in))) {
                    ALOGE("F21 sensor %d read failure", in->info.sensorHandle);
                    in->stop();
                    continue;
                }
                if (in->pending && nowNs() >= in->last->timestampNs + in->period)
                    deliver(*in, *in->pending);
            }
            if (light.retries && nowNs() >= light.retryAt) {
                if (auto sample = light.io.initialLight()) {
                    deliver(light, *sample);
                    light.retries = 0;
                } else {
                    --light.retries;
                    light.retryAt = nowNs() + 100000000;
                }
            }
        }
    }

  public:
    SubHal() {
        if (wake >= 0) worker = std::thread(&SubHal::serve, this);
    }
    ~SubHal() override {
        if (!worker.joinable()) return;
        run([&] { quitting = true; return Result::OK; });
        worker.join();
        close(wake);
    }
    const std::string getName() override { return "F21 CM4"; }
    Return<void> debug(const hidl_handle& fd, const hidl_vec<hidl_string>&) override {
        if (fd.getNativeHandle() && fd->numFds)
            run([&] {
                dprintf(fd->data[0], "F21 CM4 light=%d proximity=%d\n", light.active, proximity.active);
                return Result::OK;
            });
        return Void();
    }
    Return<Result> initialize(const sp<IHalProxyCallback>& cb) override {
        return run([&] {
            bool a = light.stop(), b = proximity.stop();
            light.period = proximity.period = 0;
            // Retry late CM4 registration even if the previous process
            // died with an enabled buffer and no client returns.
            for (auto* in : {&light, &proximity}) {
                in->recoveryAttempts = 0;
                in->recover();
            }
            callback = cb;
            return a && b && cb ? Result::OK : Result::INVALID_OPERATION;
        });
    }
    Return<void> getSensorsList_2_1(getSensorsList_2_1_cb cb) override {
        cb({light.info, proximity.info});
        return Void();
    }
    Return<Result> activate(int32_t handle, bool enabled) override {
        return run([&] {
            auto* in = find(handle);
            if (!in) return Result::BAD_VALUE;
            if (!enabled) return in->stop() ? Result::OK : Result::INVALID_OPERATION;
            if (in->active) return Result::OK;
            if (!in->ready) in->recover();
            if (!callback || !in->ready || !in->io.start()) return Result::INVALID_OPERATION;
            in->active = true;
            if (in == &light) {
                light.retries = 3;
                light.retryAt = nowNs() + 100000000;
            }
            return Result::OK;
        });
    }
    Return<Result> batch(int32_t handle, int64_t period, int64_t latency) override {
        return run([&] {
            auto* in = find(handle);
            if (!in || period < 0 || latency < 0) return Result::BAD_VALUE;
            in->period = std::min<int64_t>(period, 1000000000);
            return Result::OK;
        });
    }
    Return<Result> flush(int32_t handle) override {
        return run([&] {
            auto* in = find(handle);
            if (!in || !in->active) return Result::BAD_VALUE;
            if (!collect(*in)) return Result::INVALID_OPERATION;
            if (in->pending) deliver(*in, *in->pending);
            Report event{};
            event.sensorType = Type::META_DATA;
            event.u.meta.what = MetaDataEventType::META_DATA_FLUSH_COMPLETE;
            post(*in, event);
            return Result::OK;
        });
    }
    Return<Result> setOperationMode(OperationMode mode) override {
        return mode == OperationMode::NORMAL ? Result::OK : Result::BAD_VALUE;
    }
    Return<Result> injectSensorData_2_1(const Report&) override { return Result::INVALID_OPERATION; }
    Return<void> registerDirectChannel(const SharedMemInfo&, registerDirectChannel_cb cb) override {
        cb(Result::INVALID_OPERATION, -1);
        return Void();
    }
    Return<Result> unregisterDirectChannel(int32_t) override { return Result::INVALID_OPERATION; }
    Return<void> configDirectReport(int32_t, int32_t, RateLevel, configDirectReport_cb cb) override {
        cb(Result::INVALID_OPERATION, 0);
        return Void();
    }
};
}  // namespace f21::sensors

extern "C" android::hardware::sensors::V2_1::implementation::ISensorsSubHal*
sensorsHalGetSubHal_2_1(uint32_t* version) {
    *version = SUB_HAL_2_1_VERSION;
    static auto hal = android::sp<f21::sensors::SubHal>::make();
    return hal.get();
}
