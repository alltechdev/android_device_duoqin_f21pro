// SPDX-License-Identifier: Apache-2.0
#include "reader.h"

#include <linux/fs.h>
#include <linux/mmc/ioctl.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/sysmacros.h>
#include <unistd.h>

namespace f21 {

bool checkDevices(int misc, int card) {
    struct stat para{}, mmc{};
    uint64_t size = 0;
    return fstat(misc, &para) == 0 && S_ISBLK(para.st_mode) &&
           major(para.st_rdev) == MMC_BLOCK_MAJOR && minor(para.st_rdev) != 0 &&
           fstat(card, &mmc) == 0 && S_ISBLK(mmc.st_mode) && major(mmc.st_rdev) == MMC_BLOCK_MAJOR &&
           minor(mmc.st_rdev) == 0 && ioctl(misc, BLKGETSIZE64, &size) == 0 && size == 524288;
}

bool readRegion(int card, uint8_t* config) {
    uint8_t reply[512]{};
    mmc_ioc_cmd cmd{};
    cmd.opcode = 8;  // MMC_SEND_EXT_CSD
    cmd.flags = kSpiR1 | kR1 | (1U << 5);  // ADTC
    cmd.blksz = sizeof(reply);
    cmd.blocks = 1;
    mmc_ioc_cmd_set_data(cmd, reply);
    if (ioctl(card, MMC_IOC_CMD, &cmd) != 0 || (cmd.response[0] & kCardErrors)) return false;
    // Both supported eMMCs have 4 MiB boot regions.
    if (reply[192] < 3 || reply[192] > 8 || reply[226] != 32) return false;
    *config = reply[kPartitionConfig];
    return true;
}

bool readRecords(int misc, int card, State* state) {
    return pread(misc, state->control.data(), state->control.size(), kControlOffset) ==
                   static_cast<ssize_t>(state->control.size()) &&
           pread(misc, state->snapshot.data(), state->snapshot.size(), kSnapshotOffset) ==
                   static_cast<ssize_t>(state->snapshot.size()) &&
           readRegion(card, &state->config);
}

}  // namespace f21
