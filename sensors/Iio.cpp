// SPDX-License-Identifier: Apache-2.0
#include "Iio.h"
#include "BufferState.h"

#include <dirent.h>
#include <fcntl.h>
#include <sys/stat.h>
#include <sys/sysmacros.h>
#include <time.h>
#include <unistd.h>

#include <cerrno>
#include <charconv>

namespace f21::sensors {
namespace {

constexpr char kHub[] = "/sys/devices/platform/10500000.scp";

int64_t boottime() {
    timespec t{};
    if (clock_gettime(CLOCK_BOOTTIME, &t)) return -1;
    return t.tv_sec * 1000000000LL + t.tv_nsec;
}

std::string get(const std::string& path) {
    int fd = open(path.c_str(), O_RDONLY | O_CLOEXEC);
    if (fd < 0) return {};
    char data[64];
    ssize_t n;
    do {
        n = read(fd, data, sizeof(data));
    } while (n < 0 && errno == EINTR);
    close(fd);
    if (n <= 0 || n == sizeof(data)) return {};
    if (data[n - 1] == '\n') --n;
    return std::string(data, n);
}

bool put(const std::string& path, const std::string& value) {
    int fd = open(path.c_str(), O_WRONLY | O_CLOEXEC);
    if (fd < 0) return false;
    ssize_t n;
    do {
        n = write(fd, value.data(), value.size());
    } while (n < 0 && errno == EINTR);
    close(fd);
    return n == static_cast<ssize_t>(value.size());
}

}  // namespace

Iio::~Iio() {
    stop();
    if (fd_ >= 0) close(fd_);
}

bool Iio::discover() {
    const char* name = channel_ == Channel::Light ? "mt6761-light" : "mt6761-proximity";
    DIR* dir = opendir(kHub);
    if (!dir) return false;
    path_.clear();
    while (const auto* entry = readdir(dir)) {
        std::string node(entry->d_name);
        if (node.compare(0, 10, "iio:device") || node.size() == 10 ||
            node.find_first_not_of("0123456789", 10) != std::string::npos) continue;
        std::string path = std::string(kHub) + "/" + node + "/";
        if (get(path + "name") != name) continue;
        if (!path_.empty()) {
            path_.clear();
            break;
        }
        path_ = path;
        device_ = "/dev/" + node;
    }
    closedir(dir);
    if (path_.empty() || get(path_ + "current_timestamp_clock") != "boottime" ||
        get(path_ + "buffer/watermark") != "1") return false;

    // iio_chrdev_open holds IIO_BUSY_BIT_POS until final close on this kernel.
    // Acquire that exclusive reader before considering any sysfs changes.

    fd_ = open(device_.c_str(), O_RDONLY | O_NONBLOCK | O_CLOEXEC | O_NOFOLLOW);
    struct stat st{};
    return fd_ >= 0 && !fstat(fd_, &st) && S_ISCHR(st.st_mode) &&
           get(path_ + "dev") == std::to_string(major(st.st_rdev)) + ":" +
                                 std::to_string(minor(st.st_rdev));
}

bool Iio::configure(bool recovery) {
    DIR* dir = opendir((path_ + "scan_elements").c_str());
    if (!dir) return false;
    unsigned fields = 0;
    while (const auto* entry = readdir(dir)) {
        std::string name(entry->d_name);
        if (name.size() > 3 && name.compare(name.size() - 3, 3, "_en") == 0) ++fields;
    }
    closedir(dir);
    if (fields != (channel_ == Channel::Light ? 2u : 3u)) return false;

    std::vector<std::string> scan, selected;
    auto field = [&](const char* name, const char* type) {
        auto prefix = path_ + "scan_elements/" + name;
        if (get(prefix + "_type") != type ||
            get(prefix + "_index") != std::to_string(scan.size())) return false;
        auto state = get(prefix + "_en");
        if (state != "0" && state != "1") return false;
        scan.push_back(prefix + "_en");
        if (state == "1") selected.push_back(scan.back());
        return true;
    };
    if (channel_ == Channel::Light) {
        if (!field("in_illuminance", "le:s32/32>>0")) return false;
    } else if (!field("in_proximity0", "le:u32/32>>0") ||
               !field("in_proximity1", "le:s32/32>>0")) {
        return false;
    }
    if (!field("in_timestamp", "le:s64/64>>0")) return false;
    auto length = get(path_ + "buffer/length");
    auto enabled = get(path_ + "buffer/enable");
    if (recovery) {
        if (!recoverable(length, enabled, selected.size(), fields)) return false;
        active_ = enabled == "1";
        enabled_ = selected;
        if (length == "32") originalLength_ = "2";
        return true;
    }
    if (enabled != "0" || !selected.empty() || length.empty() ||
        length.find_first_not_of("0123456789") != std::string::npos) return false;
    for (const auto& file : scan) {
        if (!put(file, "1")) return false;
        enabled_.push_back(file);
        if (get(file) != "1") return false;
    }
    if (!put(path_ + "buffer/length", "32")) return false;
    originalLength_ = length;
    if (get(path_ + "buffer/length") != "32") return false;
    auto start = boottime();
    if (start < 0) return false;
    filter_.activate(start);
    active_ = put(path_ + "buffer/enable", "1");
    return active_ && get(path_ + "buffer/enable") == "1";
}

bool Iio::recoverServiceBuffer() {
    if (!stop()) return false;
    bool recognized = discover() && configure(true);
    return stop() && recognized;
}

bool Iio::start() {
    if (!stop()) return false;
    if (discover() && configure(false)) return true;
    stop();
    return false;
}

bool Iio::stop() {
    filter_.disable();
    if (active_) {
        if (!put(path_ + "buffer/enable", "0") || get(path_ + "buffer/enable") != "0")
            return false;
        active_ = false;
    }
    for (auto it = enabled_.begin(); it != enabled_.end();) {
        if (put(*it, "0") && get(*it) == "0")
            it = enabled_.erase(it);
        else
            ++it;
    }
    if (!originalLength_.empty()) {
        if (!put(path_ + "buffer/length", originalLength_) ||
            get(path_ + "buffer/length") != originalLength_) return false;
        originalLength_.clear();
    }
    if (!enabled_.empty()) return false;
    if (fd_ >= 0) {
        close(fd_);
        fd_ = -1;
    }
    return true;
}

std::optional<int32_t> Iio::lightLevel() const {
    if (channel_ != Channel::Light || !active_ || fd_ < 0) return std::nullopt;
    auto raw = get(path_ + "in_illuminance_raw");
    int32_t level;
    auto end = raw.data() + raw.size();
    auto result = std::from_chars(raw.data(), end, level);
    if (result.ec != std::errc{} || result.ptr != end || level < 0) return std::nullopt;
    return level;
}

std::optional<Sample> Iio::initialLight() {
    // Keep FIFO transitions that arrive while the hub query is in flight.
    auto requestNs = boottime();
    auto level = lightLevel();
    if (!level) return std::nullopt;
    return filter_.initialLight(*level, requestNs);
}

bool Iio::readAvailable(std::vector<Sample>& events) {
    if (!active_ || fd_ < 0) return false;
    uint8_t scans[32 * 16];
    ssize_t n;
    do {
        n = read(fd_, scans, sizeof(scans));
    } while (n < 0 && errno == EINTR);
    if (n < 0) return errno == EAGAIN;
    if (!n || n % 16) return false;
    auto now = boottime();
    if (now < 0) return false;
    for (ssize_t offset = 0; offset < n; offset += 16) {
        auto sample = filter_.consume(scans + offset, 16, now);
        if (sample) events.push_back(*sample);
    }
    return true;
}

}  // namespace f21::sensors
