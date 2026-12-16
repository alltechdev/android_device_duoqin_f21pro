// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <fcntl.h>
#include <unistd.h>

#include <algorithm>
#include <chrono>
#include <condition_variable>
#include <deque>
#include <memory>
#include <mutex>
#include <string>
#include <thread>

namespace f21 {

enum class TorchState { Off, On, Cooling, Fault };
enum class TorchStatus { AvailableOff, AvailableOn, Unavailable };
// A single listener can outlive multiple independent lighting intervals.
struct TorchEvent {
    TorchStatus status;
    uint64_t generation;
    uint64_t activation;
};

enum class TorchResult { Ok, Unsupported, Busy, Error };

// Kernel f21_state flushes queued LED writes and checks the PMIC.
// Never infer success from brightness_store's byte count alone.
class TorchSysfs {
    static std::string readValue(const char* path) {
        int fd = open(path, O_RDONLY | O_CLOEXEC | O_NOFOLLOW);
        if (fd < 0) return {};
        char buf[16];
        ssize_t n = read(fd, buf, sizeof(buf));
        close(fd);
        return n > 0 ? std::string(buf, n) : std::string();
    }

  public:
    bool accessible() const {
        return access("/sys/class/leds/white:torch/f21_state", R_OK) == 0 &&
               access("/sys/class/leds/white:torch/max_brightness", R_OK) == 0 &&
               access("/sys/class/leds/white:torch/brightness", R_OK | W_OK) == 0;
    }

    TorchState readState() const {
        const auto state = readValue("/sys/class/leds/white:torch/f21_state");
        const auto level = readValue("/sys/class/leds/white:torch/brightness");
        if (readValue("/sys/class/leds/white:torch/max_brightness") != "1\n")
            return TorchState::Fault;
        if (state == "on\n" && level == "1\n") return TorchState::On;
        if (state == "off\n" && level == "0\n") return TorchState::Off;
        if (state == "cooling\n" && level == "0\n") return TorchState::Cooling;
        return TorchState::Fault;
    }

    bool writeLevel(bool on) const {
        int fd = open("/sys/class/leds/white:torch/brightness", O_WRONLY | O_CLOEXEC | O_NOFOLLOW);
        if (fd < 0) return false;
        ssize_t n = write(fd, on ? "1\n" : "0\n", 2);
        return close(fd) == 0 && n == 2;
    }
};

// One instance per provider. The kernel independently enforces 3.5 s
// cutoff and cooldown. No Binder calls from the deadline worker.
// IO must outlive this object. Duration can only shorten the deadline.
template<class IO = TorchSysfs>
class F21Torch {
    using Clock = std::chrono::steady_clock;
    using Ms = std::chrono::milliseconds;
    IO& io;
    const Ms limit;
    std::mutex lock;
    std::condition_variable changed;
    bool closed = false;
    // Leave room for On, cutoff and cooling completion even when a
    // framework callback stalls. Never block shutdown on the consumer.
    static constexpr size_t kBacklog = 32;
    bool session = false;
    bool listening = false;
    uint64_t epoch = 0;
    uint64_t activation = 0;
    std::deque<TorchEvent> pending;
    TorchStatus last = TorchStatus::Unavailable;
    TorchState state = TorchState::Fault;
    Clock::time_point deadline{};
    std::thread worker;

    TorchStatus status() const {
        if (closed || session) return TorchStatus::Unavailable;
        if (state == TorchState::On) return TorchStatus::AvailableOn;
        if (state == TorchState::Off) return TorchStatus::AvailableOff;
        return TorchStatus::Unavailable;
    }

    void enqueue(TorchStatus value) {
        pending.push_back({value, epoch, activation});
    }

    void publish() {
        if (!listening || last == status()) return;
        last = status();
        // Camera open takes priority even if callbacks stall. Collapse
        // redundant open/close cycles without losing any On transition.
        if (pending.size() >= kBacklog && last == TorchStatus::Unavailable &&
            pending.back().status == TorchStatus::AvailableOff &&
            pending[pending.size() - 2].status == TorchStatus::Unavailable) {
            pending.pop_back();
        } else {
            enqueue(last);
        }
        changed.notify_all();
    }

    void update(TorchState value) {
        if (state == value) return;
        state = value;
        publish();
        changed.notify_all();
    }

    TorchResult stop() {
        const bool written = io.writeLevel(false);
        const auto actual = io.readState();
        if (!written || (actual != TorchState::Cooling && actual != TorchState::Off)) {
            update(TorchState::Fault);
            return TorchResult::Error;
        }
        update(actual);
        return TorchResult::Ok;
    }

    // Caller holds lock. Only a confirmed Off -> On may set a deadline.
    TorchResult enable() {
        if (state == TorchState::Fault) return TorchResult::Error;
        const auto actual = io.readState();
        if (actual == TorchState::Fault) {
            stop();
            return TorchResult::Error;
        }
        if (state == TorchState::On) {
            if (actual == TorchState::On && Clock::now() < deadline) {
                if (!session && listening && pending.empty()) {
                    enqueue(TorchStatus::AvailableOn);
                    changed.notify_all();
                }
                return TorchResult::Ok;
            }
            return stop() == TorchResult::Ok ? TorchResult::Busy : TorchResult::Error;
        }
        if (actual == TorchState::Cooling) {
            update(actual);
            return TorchResult::Busy;
        }
        if (actual != TorchState::Off) {
            stop();
            return TorchResult::Error;
        }
        deadline = Clock::now() + limit;
        if (!io.writeLevel(true) || io.readState() != TorchState::On || Clock::now() >= deadline) {
            stop();
            return TorchResult::Error;
        }
        ++activation;
        update(TorchState::On);
        return TorchResult::Ok;
    }

    void monitor() {
        std::unique_lock guard(lock);
        while (!closed) {
            if (state == TorchState::On) {
                if (Clock::now() >= deadline || io.readState() != TorchState::On) {
                    stop();
                    continue;
                }
                changed.wait_until(guard, std::min(deadline, Clock::now() + Ms(100)));
            } else if (state == TorchState::Cooling) {
                changed.wait_for(guard, Ms(500));
                if (!closed && state == TorchState::Cooling) {
                    auto actual = io.readState();
                    if (actual == TorchState::On) stop();
                    else update(actual);
                }
            } else {
                changed.wait(guard);
            }
        }
    }

  public:
    explicit F21Torch(IO& device, Ms maximum = Ms(3000))
        : io(device), limit(std::clamp(maximum, Ms(1), Ms(3000))) {
        state = io.readState();
        if (state == TorchState::On || state == TorchState::Fault) stop();
        worker = std::thread([this] { monitor(); });
    }

    ~F21Torch() {
        disconnect();
        worker.join();
    }

    uint64_t generation() {
        std::lock_guard guard(lock);
        return epoch;
    }

    // A new provider callback needs a fresh baseline, even mid-cooldown.
    void resync() {
        std::lock_guard guard(lock);
        ++epoch;
        pending.clear();
        listening = true;
        last = status();
        enqueue(last);
        changed.notify_all();
    }

    // Single provider dispatch thread. Deliver to Binder only after nextStatus
    // returns. The caller must disconnect and join it before destruction.
    bool nextStatus(TorchStatus& out) {
        uint64_t ignored;
        return nextStatus(out, ignored);
    }

    bool nextStatus(TorchStatus& out, uint64_t& generation) {
        TorchEvent event;
        if (!nextStatus(event)) return false;
        out = event.status;
        generation = event.generation;
        return true;
    }

    bool nextStatus(TorchEvent& out) {
        std::unique_lock guard(lock);
        if (!listening) {
            listening = true;
            last = status();
            enqueue(last);
        }
        changed.wait(guard, [this] { return closed || !pending.empty(); });
        if (closed) return false;
        out = pending.front();
        pending.pop_front();
        return true;
    }

    // Binder replies can arrive after a camera takeover or a full cooldown.
    // Check ownership and stop under the same lock, even with a slow listener.
    void rejectOn(const TorchEvent& event) {
        std::lock_guard guard(lock);
        if (closed || session || event.status != TorchStatus::AvailableOn ||
            epoch != event.generation || activation != event.activation ||
            state != TorchState::On)
            return;
        stop();
    }

    // Both lenses share the capture hardware. Reserve before V4L2 open and
    // release on open failure or session close. The controller outlives a lease.
    class Session {
        friend class F21Torch;
        // Always take this mutex before the provider lock, including close.
        std::mutex operation;
        F21Torch* owner = nullptr;
      public:
        Session() = default;
        Session(const Session&) = delete;
        Session& operator=(const Session&) = delete;
        ~Session() { reset(); }
        // Only rear capture requests may ask for illumination. Read back
        // before exposure. The kernel enforces the cooldown independently.
        TorchState begin(bool illuminate) {
            std::lock_guard op(operation);
            if (!owner) return TorchState::Fault;
            std::lock_guard guard(owner->lock);
            if (owner->closed) return TorchState::Fault;
            if (illuminate) {
                if (owner->enable() == TorchResult::Error) return TorchState::Fault;
            } else if (owner->state == TorchState::On || owner->state == TorchState::Fault) {
                if (owner->stop() != TorchResult::Ok) return TorchState::Fault;
            } else {
                auto actual = owner->io.readState();
                if (actual == TorchState::Fault || actual == TorchState::On) {
                    owner->stop();
                    return TorchState::Fault;
                }
                owner->update(actual);
            }
            return owner->state;
        }

        // Sample at the other end of the capture. Never light a dark
        // frame here, even if the next frame requests continuous torch.
        TorchState finish(bool keep) {
            std::lock_guard op(operation);
            if (!owner) return TorchState::Fault;
            std::lock_guard guard(owner->lock);
            if (owner->closed) return TorchState::Fault;
            const auto before = owner->io.readState();
            if (before == TorchState::Fault || owner->state == TorchState::Fault ||
                (before == TorchState::On && owner->state != TorchState::On)) {
                owner->stop();
                return TorchState::Fault;
            }
            if (before == TorchState::On && (!keep || Clock::now() >= owner->deadline)) {
                if (owner->stop() != TorchResult::Ok) return TorchState::Fault;
            } else {
                owner->update(before);
            }
            return before;
        }

        void reset() {
            std::lock_guard op(operation);
            if (!owner) return;
            std::lock_guard guard(owner->lock);
            if (owner->state == TorchState::On || owner->state == TorchState::Fault)
                owner->stop();
            owner->session = false;
            owner->publish();
            owner = nullptr;
        }
    };

    TorchResult reserve(Session& lease) {
        std::lock_guard op(lease.operation);
        std::lock_guard guard(lock);
        if (closed) return TorchResult::Error;
        if (session || lease.owner) return TorchResult::Busy;
        // Suppress intermediate AVAILABLE_OFF on a camera takeover.
        session = true;
        const auto actual = io.readState();
        if (actual == TorchState::On || actual == TorchState::Fault) {
            if (stop() != TorchResult::Ok) {
                session = false;
                return TorchResult::Error;
            }
        } else {
            update(actual);
        }
        lease.owner = this;
        publish();
        return TorchResult::Ok;
    }

    TorchResult set(const std::string& id, bool on) {
        if (id != "0") return TorchResult::Unsupported;
        std::lock_guard guard(lock);
        if (closed) return TorchResult::Error;
        if (session || (on && pending.size() >= kBacklog)) return TorchResult::Busy;
        if (!on) {
            auto result = stop();
            if (result == TorchResult::Ok && listening) {
                // Camera AIDL requires an OFF acknowledgment for successful
                // disable, followed by NOT_AVAILABLE during kernel cooldown.
                if (!pending.empty() && last == TorchStatus::Unavailable &&
                    pending.back().status == TorchStatus::Unavailable)
                    pending.pop_back();
                if (pending.empty() || pending.back().status != TorchStatus::AvailableOff)
                    enqueue(TorchStatus::AvailableOff);
                if (last == TorchStatus::Unavailable) enqueue(last);
                changed.notify_all();
            }
            return result;
        }
        return enable();
    }

    TorchState current() {
        std::lock_guard guard(lock);
        return closed ? TorchState::Fault : state;
    }

    // Called on provider disconnect. A replacement needs a new controller.
    TorchResult disconnect() {
        std::lock_guard guard(lock);
        closed = true;
        changed.notify_all();
        return stop();
    }
};

struct TorchUnit {
    TorchSysfs io;
    F21Torch<> controller{io};
};

// The controller must survive both the device object and any outstanding
// V4L2 session. Members are destroyed in reverse order.
struct CameraTorchLease {
    std::shared_ptr<TorchUnit> unit;
    F21Torch<>::Session session;
};
}  // namespace f21
