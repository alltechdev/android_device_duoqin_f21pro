// SPDX-License-Identifier: Apache-2.0
#include "F21Profile.h"
#include <cassert>
#include <set>
#include <utility>

using Size = std::pair<int, int>;
using f21::ScaleFormat;

static std::set<Size> outputs(const f21::Profile& sensor, ScaleFormat format) {
    std::set<Size> result;
    for (auto size : f21::scaled) {
        if (f21::canScale(sensor.width, sensor.height, size.width, size.height, format))
            assert(result.emplace(size.width, size.height).second);
    }
    return result;
}
int main() {
    const std::set<Size> common = {{320,240}, {640,480}, {800,600}, {1280,960}};
    auto privateOutputs=common;
    privateOutputs.emplace(1280,720);
    for (const auto& sensor : f21::sensors) {
        auto jpeg=common;
        if (sensor.width==2592) jpeg.emplace(2560,1920);
        assert(outputs(sensor,ScaleFormat::Jpeg)==jpeg);
        assert(outputs(sensor,ScaleFormat::Other)==privateOutputs);
        auto yuv=privateOutputs;
        yuv.insert({{960,720},{1440,1080}});
        if (sensor.width==2592)
            yuv.insert({{1920,1440},{1920,1080},{2560,1920},{2560,1440}});
        assert(outputs(sensor,ScaleFormat::FlexibleYuv)==yuv);
        assert(!f21::canScale(sensor.width,sensor.height,1279,719,ScaleFormat::FlexibleYuv));
    }
}
