// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "F21Exposure.h"

namespace f21::ae {

// The driver snapshots this pair under the V4L2 control lock at QBUF.
// G_EXT_CTRLS checks the queued settings. Sensor readback is enforced
// independently by the kernel before handing the frame to the HAL.
template <typename Request>
inline bool setPair(const Limits& limits, Pair desired, Request request) {
    if (!valid(limits, desired)) return false;
    v4l2_ext_control items[2]{};
    items[0].id = V4L2_CID_EXPOSURE;
    items[0].value = desired.lines;
    items[1].id = V4L2_CID_ANALOGUE_GAIN;
    items[1].value = desired.gain;
    v4l2_ext_controls controls{};
    controls.which = V4L2_CTRL_WHICH_CUR_VAL;
    controls.count = 2;
    controls.controls = items;
    auto matched = [&]() {
        return items[0].value == desired.lines && items[1].value == desired.gain;
    };
    if (!request(VIDIOC_S_EXT_CTRLS, &controls) || !matched()) return false;
    items[0].value = items[1].value = -1;
    return request(VIDIOC_G_EXT_CTRLS, &controls) && matched();
}

}  // namespace f21::ae
