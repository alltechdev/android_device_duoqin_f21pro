// SPDX-License-Identifier: Apache-2.0
#define LOG_TAG "F21Camera"
#include "ExternalCameraDevice.h"
#include "F21Profile.h"
#include "convert.h"

#include <aidl/android/hardware/camera/provider/BnCameraProvider.h>
#include <android-base/unique_fd.h>
#include <android/binder_manager.h>
#include <android/binder_process.h>
#include <dirent.h>
#include <cerrno>
#include <fcntl.h>
#include <log/log.h>
#include <map>
#include <mutex>
#include <unistd.h>
#include <sys/inotify.h>
#include <set>
#include <signal.h>

namespace {
using namespace ::aidl::android::hardware::camera::provider;
using ::aidl::android::hardware::camera::common::CameraDeviceStatus;
using ::aidl::android::hardware::camera::common::Status;
using ::aidl::android::hardware::camera::common::TorchModeStatus;
using ::aidl::android::hardware::camera::common::VendorTagSection;
using ::aidl::android::hardware::camera::device::ICameraDevice;
using ::android::hardware::camera::device::implementation::ExternalCameraDevice;
using ::android::hardware::camera::device::implementation::fromStatus;
using ::android::hardware::camera::external::common::ExternalCameraConfig;
using ndk::ScopedAStatus;

bool videoNode(const std::string& name) {
    return name.size() > 5 && name.compare(0, 5, "video") == 0 &&
           name.find_first_not_of("0123456789", 5) == std::string::npos;
}

class F21Provider final : public BnCameraProvider {
    std::map<std::string, std::shared_ptr<ExternalCameraDevice>> devices;
    // Only the main thread probes nodes. Binder threads see initialized devices.
    std::set<std::string> knownPaths;
    bool listed = false;
    std::mutex lock;
    std::shared_ptr<ICameraProviderCallback> callback;
    const std::shared_ptr<f21::TorchUnit> torch =
            f21::TorchSysfs().accessible() ? std::make_shared<f21::TorchUnit>() : nullptr;
    std::thread dispatcher;

    void dispatchTorch() {
        const auto rear = f21::deviceName(f21::sensors[0]);
        f21::TorchEvent event;
        while (torch->controller.nextStatus(event)) {
            std::shared_ptr<ICameraProviderCallback> cb;
            {
                std::lock_guard guard(lock);
                if (!callback || !devices.count(rear) ||
                    event.generation != torch->controller.generation()) continue;
                cb = callback;
            }
            auto mode = TorchModeStatus::NOT_AVAILABLE;
            if (event.status == f21::TorchStatus::AvailableOn) mode = TorchModeStatus::AVAILABLE_ON;
            if (event.status == f21::TorchStatus::AvailableOff) mode = TorchModeStatus::AVAILABLE_OFF;
            // Binder may synchronously reenter. Hold neither lock here.
            if (!cb->torchModeStatusChange(rear, mode).isOk()) {
                ALOGE("Rear torch callback failed");
                std::lock_guard guard(lock);
                // A rejected torch notification must not drop camera
                // discovery callbacks or recursively trigger another OFF.
                if (callback == cb) torch->controller.rejectOn(event);
            }
        }
    }

  public:
    F21Provider() {
        if (torch) dispatcher = std::thread([this] { dispatchTorch(); });
    }

    ~F21Provider() override {
        if (torch) {
            torch->controller.disconnect();
            dispatcher.join();
        }
    }

    // Identity is fixed for the lifetime of this service. The video minor
    // number is a path to open, never the Android camera ID.
    void discover() {
        DIR* dir = opendir("/dev");
        if (!dir) {
            ALOGE("Cannot enumerate /dev: %s", strerror(errno));
            return;
        }
        while (auto* entry = readdir(dir)) {
            std::string name(entry->d_name);
            if (!videoNode(name) || knownPaths.count(name)) continue;
            std::string path = "/dev/" + name;
            android::base::unique_fd fd(open(path.c_str(), O_RDWR | O_CLOEXEC | O_NOFOLLOW));
            if (fd.get() < 0) continue;
            auto sensor = f21::identify(fd.get());
            if (!sensor) continue;
            ExternalCameraConfig cfg;
            cfg.sensorId = sensor->id;
            cfg.orientation = sensor->orientation;
            cfg.fpsLimits = {{{sensor->width, sensor->height}, 120.0}};
            cfg.maxJpegBufSize = 2 * sensor->width * sensor->height + 65536;
            auto device = ndk::SharedRefBase::make<ExternalCameraDevice>(path, cfg, torch);
            if (device->isInitFailed()) {
                ALOGE("Initialization failed for %s at %s", sensor->card, path.c_str());
                continue;
            }
            const auto id = f21::deviceName(*sensor);
            std::shared_ptr<ICameraProviderCallback> notify;
            {
                std::lock_guard<std::mutex> guard(lock);
                if (!devices.emplace(id, device).second) continue;
                knownPaths.insert(name);
                if (listed) notify = callback;
            }
            // CameraService can synchronously request the new interface here.
            if (notify && !notify->cameraDeviceStatusChange(id, CameraDeviceStatus::PRESENT).isOk())
                ALOGE("Camera status callback failed for %s", id.c_str());
            if (torch && id == f21::deviceName(f21::sensors[0])) torch->controller.resync();
            ALOGI("Discovered %s on %s as %s", sensor->card, path.c_str(), sensor->id);
        }
        closedir(dir);
    }
    void watch(int fd) {
        if (fd < 0) {
            // Cover delayed boot-time probes without permanent polling.
            for (int retry = 0; retry < 30 && knownPaths.size() < 2; ++retry) {
                sleep(1);
                discover();
            }
            return;
        }
        alignas(inotify_event) char data[4096];
        while (knownPaths.size() < 2) {
            const ssize_t n = TEMP_FAILURE_RETRY(read(fd, data, sizeof(data)));
            if (n <= 0) {
                ALOGE("Camera watch failed: %s", strerror(errno));
                return;
            }
            bool changed = false;
            for (ssize_t i = 0; i < n;) {
                const auto* ev = reinterpret_cast<const inotify_event*>(data + i);
                if ((ev->mask & IN_Q_OVERFLOW) || (ev->len && videoNode(ev->name)))
                    changed = true;
                i += sizeof(*ev) + ev->len;
            }
            if (changed) discover();
        }
    }

    ScopedAStatus setCallback(const std::shared_ptr<ICameraProviderCallback>& cb) override {
        if (!cb) return fromStatus(Status::ILLEGAL_ARGUMENT);
        std::lock_guard<std::mutex> guard(lock);
        if (torch) {
            if (callback && callback != cb) torch->controller.set("0", false);
            torch->controller.resync();
        }
        callback = cb;
        listed = false;
        return ScopedAStatus::ok();
    }
    ScopedAStatus getCameraIdList(std::vector<std::string>* out) override {
        if (!out) return fromStatus(Status::ILLEGAL_ARGUMENT);
        std::lock_guard<std::mutex> guard(lock);
        listed = true;
        out->clear();
        for (const auto& device : devices) out->push_back(device.first);
        return ScopedAStatus::ok();
    }
    ScopedAStatus getCameraDeviceInterface(const std::string& name,
                                          std::shared_ptr<ICameraDevice>* out) override {
        if (!out) return fromStatus(Status::ILLEGAL_ARGUMENT);
        std::lock_guard<std::mutex> guard(lock);
        auto it = devices.find(name);
        if (it == devices.end()) return fromStatus(Status::ILLEGAL_ARGUMENT);
        *out = it->second;
        return ScopedAStatus::ok();
    }
    ScopedAStatus getVendorTags(std::vector<VendorTagSection>* tags) override {
        if (!tags) return fromStatus(Status::ILLEGAL_ARGUMENT);
        tags->clear();
        return ScopedAStatus::ok();
    }
    // Both cameras are fixed to the chassis and share a single capture path.
    ScopedAStatus notifyDeviceStateChange(int64_t) override { return ScopedAStatus::ok(); }
    ScopedAStatus getConcurrentCameraIds(std::vector<ConcurrentCameraIdCombination>* ids) override {
        if (!ids) return fromStatus(Status::ILLEGAL_ARGUMENT);
        ids->clear();
        return ScopedAStatus::ok();
    }
    ScopedAStatus isConcurrentStreamCombinationSupported(
            const std::vector<CameraIdAndStreamCombination>&, bool* out) override {
        if (!out) return fromStatus(Status::ILLEGAL_ARGUMENT);
        *out = false;
        return ScopedAStatus::ok();
    }
};
}  // namespace

int main() {
    // A timed-out dumpsys can close its read end while a Binder dump is writing.
    if (signal(SIGPIPE, SIG_IGN) == SIG_ERR) {
        ALOGE("Cannot ignore SIGPIPE: %s", strerror(errno));
        return 1;
    }
    ABinderProcess_setThreadPoolMaxThreadCount(6);
    // Subscribe before enumeration so a node created during startup cannot be lost.
    android::base::unique_fd events(inotify_init1(IN_CLOEXEC));
    if (events.get() < 0 ||
        inotify_add_watch(events.get(), "/dev", IN_CREATE | IN_MOVED_TO | IN_ATTRIB) < 0) {
        ALOGE("Cannot watch /dev: %s", strerror(errno));
        events.reset();
    }
    auto provider = ndk::SharedRefBase::make<F21Provider>();
    provider->discover();
    auto service = std::string(F21Provider::descriptor) + "/internal/0";
    if (AServiceManager_addService(provider->asBinder().get(), service.c_str()) != STATUS_OK) {
        ALOGE("Failed to register %s", service.c_str());
        return 1;
    }
    ABinderProcess_startThreadPool();
    provider->watch(events.get());
    events.reset();
    ABinderProcess_joinThreadPool();
    return 1;
}
