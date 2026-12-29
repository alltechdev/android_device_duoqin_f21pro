// SPDX-License-Identifier: Apache-2.0
#include "emmc.h"

#include "reader.h"

#include <fcntl.h>
#include <linux/mmc/ioctl.h>
#include <sys/file.h>
#include <sys/ioctl.h>
#include <unistd.h>

namespace f21 {
namespace {

// Both records fit within one sector. Keep the other bytes, including
// recovery's adjacent data, outside the write. Refuse short or stale I/O.
template <typename T>
bool replace(int fd, int offset, const T& before, const T& after) {
    T data{};
    constexpr ssize_t size = sizeof(T);
    return pread(fd, data.data(), size, offset) == size && data == before &&
           pwrite(fd, after.data(), size, offset) == size && fsync(fd) == 0 &&
           pread(fd, data.data(), size, offset) == size && data == after;
}

}  // namespace

Emmc::Emmc(bool modify) : modify_(modify) {
    misc_ = open(kMisc, (modify ? O_RDWR : O_RDONLY) | O_CLOEXEC);
    if (misc_ < 0 || flock(misc_, (modify ? LOCK_EX : LOCK_SH) | LOCK_NB) < 0) return;
    // Never open the whole disk for data writes. MMC_IOC_CMD is the only
    // path used to address the eMMC boot selector.
    card_ = open(kCard, O_RDONLY | O_NOFOLLOW | O_CLOEXEC);
    ready_ = card_ >= 0 && checkDevices(misc_, card_);
}

Emmc::~Emmc() {
    if (card_ >= 0) close(card_);
    if (misc_ >= 0) close(misc_);
}

bool Emmc::read(State* state) {
    return ready_ && readRecords(misc_, card_, state);
}

bool Emmc::writeControl(const Control& before, const Control& after) {
    return ready_ && modify_ && replace(misc_, kControlOffset, before, after);
}

bool Emmc::writeSnapshot(const Snapshot& before, const Snapshot& after) {
    return ready_ && modify_ && replace(misc_, kSnapshotOffset, before, after);
}

bool Emmc::selectRegion(uint8_t before, uint8_t after) {
    // Preserve BOOT_ACK and all non-selector bits. Never set PARTITION_ACCESS.
    if (!ready_ || !modify_ || ((before ^ after) & ~0x38) || (before & 0x87) ||
        ((before & 0x38) != 8 && (before & 0x38) != 16) ||
        ((after & 0x38) != 8 && (after & 0x38) != 16)) return false;
    uint8_t actual = 0;
    if (!readRegion(card_, &actual) || actual != before) return false;
    if (before == after) return true;
    mmc_ioc_cmd cmd{};
    cmd.opcode = 6;  // MMC_SWITCH: write byte, normal command set.
    cmd.arg = (3U << 24) | (kPartitionConfig << 16) | (uint32_t(after) << 8) | 1U;
    cmd.flags = kR1 | (1U << 3);  // R1b
    return ioctl(card_, MMC_IOC_CMD, &cmd) == 0 && !(cmd.response[0] & kCardErrors) &&
           readRegion(card_, &actual) && actual == after;
}

}  // namespace f21
