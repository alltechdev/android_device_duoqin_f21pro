// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "control.h"

namespace f21 {

inline constexpr char kMisc[] = "/dev/block/by-name/para";
inline constexpr char kCard[] = "/dev/block/mmcblk0";
inline constexpr int kControlOffset = 2048;
inline constexpr int kSnapshotOffset = 32768;
inline constexpr int kPartitionConfig = 179;
inline constexpr uint32_t kR1 = (1U << 0) | (1U << 2) | (1U << 4);
inline constexpr uint32_t kSpiR1 = 1U << 7;
inline constexpr uint32_t kCardErrors = 0xfff9a080U;

bool checkDevices(int misc, int card);
bool readRegion(int card, uint8_t* config);
bool readRecords(int misc, int card, State* state);

}  // namespace f21
