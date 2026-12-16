// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <linux/videodev2.h>
#include <sys/ioctl.h>
#include <atomic>
#include <cerrno>
#include <chrono>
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

// The stopped sensor has a measured period, not a programmable AE rate.
inline int64_t durationNs(uint32_t numerator, uint32_t denominator) {
    if (!numerator || !denominator || denominator > 120ULL * numerator) return 0;
    return 1000000000LL * numerator / denominator;
}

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

struct Size { int32_t width, height; };
inline constexpr Size scaled[] = {
        {320, 240}, {640, 480}, {800, 600}, {1280, 720}, {1280, 960}, {2560, 1920},
};

// The provider always captures the full sensor. The 16:9 stream uses the
// session's vertical center crop before scaling to the recorder surface.
inline bool canScale(int32_t w, int32_t h, int32_t ow, int32_t oh, bool jpeg) {
    if (ow >= w || oh >= h || int64_t(w) * 3 != int64_t(h) * 4) return false;
    for (auto s : scaled) {
        if (s.width != ow || s.height != oh) continue;
        if (ow == 1280 && oh == 720) return !jpeg;
        if (ow == 2560 && oh == 1920) return jpeg;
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
