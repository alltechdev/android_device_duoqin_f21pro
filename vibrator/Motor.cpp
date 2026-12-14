// SPDX-License-Identifier: Apache-2.0
#include "Motor.h"

#include <dirent.h>
#include <fcntl.h>
#include <linux/input.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include <algorithm>
#include <cerrno>
#include <cstring>

namespace f21 {

static bool isMotor(int fd) {
    constexpr char name[] = "regulator-haptic";
    char actual[sizeof(name)]{};
    if (ioctl(fd, EVIOCGNAME(sizeof(actual)), actual) != static_cast<int>(sizeof(name)) ||
        memcmp(actual, name, sizeof(name)) != 0)
        return false;

    unsigned char bits[(FF_CNT + 7) / 8]{};
    return ioctl(fd, EVIOCGBIT(EV_FF, sizeof(bits)), bits) > FF_RUMBLE / 8 &&
           (bits[FF_RUMBLE / 8] & (1u << (FF_RUMBLE % 8)));
}

static int findMotor() {
    DIR* dir = opendir("/dev/input");
    if (!dir) return -errno;
    int result = -ENODEV;
    while (const auto* entry = readdir(dir)) {
        if (strncmp(entry->d_name, "event", 5) != 0) continue;
        const int fd = openat(dirfd(dir), entry->d_name, O_WRONLY | O_CLOEXEC | O_NOFOLLOW);
        if (fd < 0) continue;
        if (isMotor(fd)) {
            result = fd;
            break;
        }
        close(fd);
    }
    closedir(dir);
    return result;
}

Motor::~Motor() {
    if (fd_ >= 0) close(fd_);
}

int Motor::disconnect(int error) {
    // Evdev flushes the file's effects on close, including after a failed start.
    close(fd_);
    fd_ = effect_ = -1;
    return error;
}

int Motor::off() {
    if (effect_ < 0) return 0;
    // input_ff_erase stops playback and releases the slot in one operation.
    if (ioctl(fd_, EVIOCRMFF, effect_) < 0) return disconnect(errno);
    effect_ = -1;
    return 0;
}

int Motor::on(int32_t timeoutMs) {
    if (timeoutMs < 0) return EINVAL;
    if (int error = off()) return error;
    // Zero means unlimited playback in ff-memless. Stock treats zero as off.
    if (timeoutMs == 0) return 0;
    if (fd_ < 0) {
        const int fd = findMotor();
        if (fd < 0) return -fd;
        fd_ = fd;
    }

    ff_effect effect{};
    effect.type = FF_RUMBLE;
    effect.id = -1;
    effect.replay.length = static_cast<uint16_t>(std::clamp(timeoutMs, 15, 15000));
    effect.u.rumble.strong_magnitude = UINT16_MAX;
    if (ioctl(fd_, EVIOCSFF, &effect) < 0) return disconnect(errno);
    effect_ = effect.id;

    input_event play{};
    play.type = EV_FF;
    play.code = effect.id;
    play.value = 1;
    const auto sent = write(fd_, &play, sizeof(play));
    if (sent != sizeof(play)) return disconnect(sent < 0 ? errno : EIO);
    return 0;
}

}  // namespace f21
