// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <linux/videodev2.h>
#include <sys/ioctl.h>
#include <atomic>
#include <cerrno>
#include <chrono>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <poll.h>
#include <cstdint>
#include <cstring>
#include <string>

namespace f21 {

struct Profile {
    const char* card;
    const char* id;
    int32_t orientation;
    int32_t width;
    int32_t height;
};

inline constexpr Profile sensors[] = {
        {"F21 SP5508 rear", "0", 90, 2592, 1944},
        {"F21 OV02B10 front", "1", 270, 1600, 1200},
};

inline const Profile* identify(const v4l2_capability& cap) {
    constexpr uint32_t required = V4L2_CAP_VIDEO_CAPTURE | V4L2_CAP_STREAMING;
    if ((cap.device_caps & required) != required ||
        std::strncmp(reinterpret_cast<const char*>(cap.driver), "f21-capture",
                     sizeof(cap.driver)) != 0) return nullptr;
    for (const auto& sensor : sensors) {
        if (std::strncmp(reinterpret_cast<const char*>(cap.card), sensor.card,
                         sizeof(cap.card)) == 0) return &sensor;
    }
    return nullptr;
}

inline const Profile* identify(int fd) {
    v4l2_capability cap{};
    return ioctl(fd, VIDIOC_QUERYCAP, &cap) == 0 ? identify(cap) : nullptr;
}

inline std::string deviceName(const Profile& sensor) {
    return std::string("device@1.1/internal/") + sensor.id;
}

// The stopped driver's V4L2 period includes the original qualification cycle.
inline int64_t durationNs(uint32_t numerator, uint32_t denominator) {
    if (!numerator || !denominator || denominator > 120ULL * numerator) return 0;
    return 1000000000LL * numerator / denominator;
}

struct FrameDurations {
    int64_t minimum;
    int64_t nominal;
    int64_t maximum;

    // AE controls the sensor. Only manual, slower requests need pacing.
    int64_t target(bool automatic, int64_t requested) const {
        if (automatic || requested <= minimum) return minimum;
        return requested > maximum ? maximum : requested;
    }
};

inline FrameDurations frameDurations(const std::string& id, int64_t profile) {
    // Both routes still use the same full-size readout for all output sizes.
    // Warm F21 recordings including VGA, HD and dual streams reached 329.242 ms.
    // Use whole ms for the minimum and the warm median for isolated captures.
    // Keep the existing upper limit and the separate V4L2 timeout calculation.
    if ((id == "0" && profile == 1905000000) || (id == "1" && profile == 1864000000))
        return {329000000, 365000000, profile};
    return {profile, profile, profile};
}

// Pair a frame with its successor, never with the preceding frame. A capture
// is only started by a real request. A single shot needs no lookahead.
class FramePeriod {
    const FrameDurations bounds;
    const int64_t queued, stamp, target;
    std::mutex lock;
    std::condition_variable ready;
    enum class State { Open, Pending, Final };
    State state = State::Open;
    int64_t duration;

  public:
    // A paired request follows a successful dequeue, so the queue is warm
    // with no discarded slot pending. Allow maximum pacing, one slot wait,
    // one warm poll and scheduling slack. A stuck ioctl can outlive them.
    static constexpr auto metadataTimeout = std::chrono::seconds(10);
    const bool pacedTorch;

    FramePeriod(FrameDurations limits, int64_t start, int64_t end, int64_t period,
                bool retainedTorch = false)
        : bounds(limits), queued(start), stamp(end), target(period),
          duration(target > bounds.minimum ? target : bounds.nominal),
          pacedTorch(retainedTorch && target > bounds.minimum) {}

    // The request thread owns QBUF. Space manual requests by their QBUF
    // starts so that processing time already spent counts toward the period.
    // Do this before activating any flash. A flush interrupts the wait.
    template <typename Now>
    bool begin(const std::atomic<unsigned>& cancelling, Now now) {
        if (cancelling.load()) return false;
        {
            std::lock_guard<std::mutex> guard(lock);
            // Only pair before the previous result was committed. If the
            // client paused, still honor any remaining manual pacing.
            if (state == State::Open) state = State::Pending;
        }
        while (!cancelling.load() && target > bounds.minimum) {
            const int64_t remaining = target - (now() - queued);
            if (remaining <= 0) break;
            std::this_thread::sleep_for(std::chrono::nanoseconds(
                    remaining < 20000000 ? remaining : 20000000));
        }
        return !cancelling.load();
    }

    void complete(int64_t next) {
        {
            std::lock_guard<std::mutex> guard(lock);
            if (state != State::Pending) return;
            // The maximum limits requests, not measured receiver times.
            // Failed or cancelled captures have no following timestamp.
            if (next > stamp) duration = next - stamp;
            state = State::Final;
        }
        ready.notify_all();
    }

    // Check before handing back buffers. Wait only for metadata, with no
    // stream, buffer or device lock held and only for an accepted successor.
    int64_t result(bool wait) {
        std::unique_lock<std::mutex> guard(lock);
        if (state == State::Open) state = State::Final;  // no admitted successor
        if (state == State::Pending) {
            if (!wait) return 0;
            // Late completion must never change an already returned error.
            if (!ready.wait_for(guard, metadataTimeout, [this] { return state == State::Final; })) {
                state = State::Final;
                duration = -ETIMEDOUT;
            }
        }
        return duration;
    }
};

// The F21 driver reports the monotonic time when it first observed drain.
// Keep the kernel timestamp. A userspace wakeup can be much later.
inline int64_t captureTime(const v4l2_buffer& b, int64_t start, int64_t now) {
    if ((b.flags & V4L2_BUF_FLAG_TIMESTAMP_MASK) != V4L2_BUF_FLAG_TIMESTAMP_MONOTONIC ||
        b.timestamp.tv_sec < 0 || b.timestamp.tv_sec > now / 1000000000LL ||
        b.timestamp.tv_usec < 0 || b.timestamp.tv_usec >= 1000000) return 0;
    const auto t = b.timestamp.tv_sec * 1000000000LL + b.timestamp.tv_usec * 1000LL;
    // V4L2 timeval only retains whole microseconds.
    return t < start - 999 || t > now ? 0 : t;
}

// A cold queue may run the selected camera's output-disabled control and
// two stopped captures before delivering the third verified frame.
inline std::chrono::nanoseconds frameWait(std::chrono::nanoseconds period, bool first) {
    const auto normal = period * 2 + std::chrono::milliseconds(500);
    const auto cold = std::chrono::seconds(8);
    return first && normal < cold ? cold : normal;
}

inline int waitForFrame(int fd, const std::atomic<unsigned>& cancelling,
                        std::chrono::steady_clock::time_point deadline) {
    pollfd pfd{fd, POLLIN, 0};
    while (!cancelling.load()) {
        if (std::chrono::steady_clock::now() >= deadline) return -ETIMEDOUT;
        int ret = poll(&pfd, 1, 20);
        if (ret < 0 && errno != EINTR) return -errno;
        if (ret > 0) {
            if (pfd.revents & (POLLERR | POLLHUP | POLLNVAL)) return -EIO;
            if (pfd.revents & POLLIN) return cancelling.load() ? -ECANCELED : 0;
        }
    }
    return -ECANCELED;
}

enum class ScaleFormat { Jpeg, FlexibleYuv, Other };
struct Size { int32_t width, height; bool flexibleYuvOnly = false; };
inline constexpr Size scaled[] = {
        {320, 240}, {640, 480}, {800, 600}, {1280, 720}, {1280, 960}, {2560, 1920},
        {960, 720, true}, {1440, 1080, true}, {1920, 1080, true},
        {1920, 1440, true}, {2560, 1440, true},
};

// The provider always captures the full sensor. The 16:9 stream uses the
// session's vertical center crop before scaling to the recorder surface.
inline bool canScale(int32_t w, int32_t h, int32_t ow, int32_t oh, ScaleFormat format) {
    if (ow >= w || oh >= h || int64_t(w) * 3 != int64_t(h) * 4) return false;
    for (auto s : scaled) {
        if (s.width != ow || s.height != oh) continue;
        if (s.flexibleYuvOnly) return format == ScaleFormat::FlexibleYuv;
        if (ow == 1280 && oh == 720) return format != ScaleFormat::Jpeg;
        if (ow == 2560 && oh == 1920) return format != ScaleFormat::Other;
        return true;
    }
    return false;
}

template <typename Layout>
inline bool validOutput(const Layout& layout, int32_t width) {
    if (width <= 0 || width % 2 || !layout.y || !layout.cb || !layout.cr ||
        layout.cb == layout.cr || layout.y == layout.cb || layout.y == layout.cr ||
        (layout.chroma_step != 1 && layout.chroma_step != 2)) return false;
    const auto cb = reinterpret_cast<uintptr_t>(layout.cb);
    const auto cr = reinterpret_cast<uintptr_t>(layout.cr);
    if (layout.chroma_step == 2 && (cb > cr ? cb - cr : cr - cb) != 1) return false;
    return layout.ystride >= size_t(width) && layout.ystride <= INT32_MAX &&
           layout.cstride >= size_t(width / 2) * layout.chroma_step &&
           layout.cstride <= INT32_MAX;
}

}  // namespace f21
