// SPDX-License-Identifier: Apache-2.0
// Exercise the production evdev backend against one temporary event file.
#include "../Motor.h"

#include <dirent.h>
#include <fcntl.h>
#include <linux/input.h>
#include <sys/ioctl.h>
#include <unistd.h>

#include <algorithm>
#include <cassert>
#include <cerrno>
#include <cstdarg>
#include <cstdlib>
#include <cstring>
#include <string>

namespace {
char root[] = "/tmp/f21-rumble-XXXXXX";
const char* name = "regulator-haptic-extra";
bool rumble = false;
unsigned long fail = 0;
bool shortWrite = false;
int uploads = 0;
int plays = 0;
int stops = 0;
int device = -1;
constexpr int slot = 3;
uint16_t length = 0;
}  // namespace

extern "C" DIR* __real_opendir(const char*);
extern "C" DIR* __wrap_opendir(const char* path) {
    assert(strcmp(path, "/dev/input") == 0);
    return __real_opendir(root);
}

extern "C" int __wrap_ioctl(int fd, unsigned long request, ...) {
    assert((fcntl(fd, F_GETFL) & O_ACCMODE) == O_WRONLY);
    if (request == fail) {
        errno = ENODEV;
        return -1;
    }
    va_list args;
    va_start(args, request);
    int result = 0;
    if (_IOC_NR(request) == _IOC_NR(EVIOCGNAME(0))) {
        result = std::min(strlen(name) + 1, static_cast<size_t>(_IOC_SIZE(request)));
        memcpy(va_arg(args, char*), name, result);
    } else if (request == EVIOCGBIT(EV_FF, (FF_CNT + 7) / 8)) {
        auto* bits = va_arg(args, unsigned char*);
        if (rumble) bits[FF_RUMBLE / 8] = 1u << (FF_RUMBLE % 8);
        result = _IOC_SIZE(request);
    } else if (request == EVIOCSFF) {
        auto* effect = va_arg(args, ff_effect*);
        assert(effect->id == -1 && effect->type == FF_RUMBLE);
        assert(effect->u.rumble.strong_magnitude == UINT16_MAX);
        assert(effect->u.rumble.weak_magnitude == 0 && effect->replay.delay == 0);
        length = effect->replay.length;
        effect->id = slot;
        device = fd;
        ++uploads;
    } else {
        assert(request == EVIOCRMFF && fd == device && va_arg(args, int) == slot);
        ++stops;
    }
    va_end(args);
    return result;
}

extern "C" ssize_t __wrap_write(int fd, const void* data, size_t size) {
    assert(fd == device && size == sizeof(input_event));
    const auto* event = static_cast<const input_event*>(data);
    assert(event->type == EV_FF && event->code == slot && event->value == 1);
    if (shortWrite) return 0;
    ++plays;
    return size;
}

int main() {
    assert(mkdtemp(root));
    const std::string path = std::string(root) + "/event27";
    f21::Motor motor;
    assert(motor.off() == 0 && motor.on(0) == 0 && motor.on(-1) == EINVAL);
    assert(motor.on(25) == ENODEV);
    assert(close(open(path.c_str(), O_CREAT | O_EXCL | O_WRONLY, 0600)) == 0);
    rumble = true;
    assert(motor.on(25) == ENODEV);  // Reject a shared prefix.
    name = "regulator-haptic";
    rumble = false;
    assert(motor.on(25) == ENODEV && uploads == 0);
    rumble = true;
    assert(motor.on(1) == 0 && length == 15);
    assert(motor.on(500) == 0 && length == 500 && stops == 1);
    assert(motor.on(INT32_MAX) == 0 && length == 15000 && stops == 2);
    assert(motor.on(0) == 0 && stops == 3 && plays == 3);
    assert(motor.off() == 0 && stops == 3);
    fail = EVIOCSFF;
    assert(motor.on(15) == ENODEV && fcntl(device, F_GETFD) == -1);
    fail = 0;
    shortWrite = true;
    assert(motor.on(15) == EIO && fcntl(device, F_GETFD) == -1);
    shortWrite = false;
    assert(motor.on(15) == 0 && length == 15);
    fail = EVIOCRMFF;
    assert(motor.off() == ENODEV && fcntl(device, F_GETFD) == -1);
    fail = 0;
    assert(motor.on(15000) == 0 && length == 15000 && motor.off() == 0);
    assert(unlink(path.c_str()) == 0 && rmdir(root) == 0);
}
