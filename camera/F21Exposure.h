// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <stddef.h>
#include <stdint.h>

#include "F21Raw10.h"

namespace f21::ae {

struct Pair {
    int32_t lines;
    int32_t gain;
};

inline constexpr bool operator==(Pair a, Pair b) {
    return a.lines == b.lines && a.gain == b.gain;
}

inline constexpr bool operator!=(Pair a, Pair b) {
    return !(a == b);
}

struct Limits {
    int32_t minLines;
    int32_t maxLines;
    int32_t defaultLines;
    int32_t maxGain;
};

inline constexpr Limits rear{8, 1982, 1590, 248};
inline constexpr Limits front{4, 1212, 538, 240};

inline constexpr int32_t minGain = 16;
inline constexpr int32_t lineStep = 2;

inline constexpr Pair defaults(const Limits& l) {
    return {l.defaultLines, l.maxGain};
}

inline constexpr bool validLimits(const Limits& l) {
    return l.minLines >= 2 &&
           l.minLines % lineStep == 0 &&
           l.maxLines >= l.minLines &&
           l.maxLines <= 8192 &&
           l.maxLines % lineStep == 0 &&
           l.defaultLines >= l.minLines &&
           l.defaultLines <= l.maxLines &&
           l.defaultLines % lineStep == 0 &&
           l.maxGain >= minGain &&
           l.maxGain <= 1024;
}

inline constexpr bool valid(const Limits& l, Pair p) {
    return validLimits(l) &&
           p.lines >= l.minLines &&
           p.lines <= l.maxLines &&
           (p.lines - l.minLines) % lineStep == 0 &&
           p.gain >= minGain &&
           p.gain <= l.maxGain;
}

static_assert(valid(rear, defaults(rear)));
static_assert(valid(front, defaults(front)));

inline constexpr uint32_t gridWidth = 64;
inline constexpr uint32_t gridHeight = 48;
inline constexpr uint32_t tiles = gridWidth * gridHeight;
inline constexpr uint32_t sites = tiles * 4;

// Initial tuning in RAW10 code values, not physical light units.
inline constexpr uint32_t target = 320;
inline constexpr uint32_t deadband = 32;
inline constexpr uint32_t nearClip = 1000;
inline constexpr uint32_t nearFloor = 32;

struct Stats {
    uint32_t green;       // Mean of both green sites, 0..1023.
    uint32_t saturated;   // Individual CFA sites >= nearClip.
    uint32_t floor;       // Individual CFA sites <= nearFloor.
};

// Same tight MIPI RAW10 packing contract as F21Raw10.h.
// No allocation, demosaic, image copy or retained buffer pointer.
inline bool measure(uint32_t format, const uint8_t* raw,
                    size_t bytes, size_t width, size_t height,
                    Stats& out) {
    out = {};

    const int red = f21::redIndex(format);
    if (red < 0 || !raw ||
        width < 2 * gridWidth || width > 8192 || width % 4 ||
        height < 2 * gridHeight || height > 8192 || height % 2)
        return false;

    const size_t stride = width / 4 * 5;
    if (bytes != stride * height)
        return false;

    auto sample = [&](size_t x, size_t y) -> uint32_t {
        const auto* p = raw + y * stride + (x / 4) * 5;
        const unsigned k = static_cast<unsigned>(x % 4);
        return (uint32_t(p[k]) << 2) |
               ((uint32_t(p[4]) >> (2 * k)) & 3u);
    };

    uint32_t greenSum = 0;
    uint32_t clipped = 0;
    uint32_t dark = 0;

    for (uint32_t j = 0; j < gridHeight; ++j) {
        // Select the centre tile in Bayer-block coordinates.
        const size_t y = 2 * (((2 * j + 1) * (height / 2)) /
                              (2 * gridHeight));

        for (uint32_t i = 0; i < gridWidth; ++i) {
            const size_t x = 2 * (((2 * i + 1) * (width / 2)) /
                                  (2 * gridWidth));

            for (int k = 0; k < 4; ++k) {
                const uint32_t v = sample(x + (k & 1),
                                          y + (k >> 1));
                const int phase = k ^ red;

                if (phase == 1 || phase == 2)
                    greenSum += v;

                clipped += v >= nearClip;
                dark += v <= nearFloor;
            }
        }
    }

    out.green = (greenSum + tiles) / (2 * tiles);
    out.saturated = clipped;
    out.floor = dark;
    return true;
}

enum class State : uint8_t {
    Invalid,
    Settled,
    Increasing,
    Decreasing,
    DarkLimit,
    BrightLimit,
};

struct Decision {
    Pair next;
    State state;
};

inline constexpr bool validStats(const Stats& s) {
    return s.green <= 1023 &&
           s.saturated <= sites &&
           s.floor <= sites &&
           s.floor <= sites - s.saturated;
}

inline constexpr int32_t clamp(int32_t v, int32_t lo, int32_t hi) {
    return v < lo ? lo : (v > hi ? hi : v);
}

// Q8 multiplier, constrained by decide() to [128, 512].
// Round to the nearest control step and ensure progress when possible.
inline int32_t scaled(int32_t current, uint32_t q8,
                      int32_t low, int32_t high, int32_t step) {
    const uint64_t n = uint64_t(current) * q8;
    const uint32_t d = 256u * uint32_t(step);

    int32_t value = static_cast<int32_t>(
            ((n + d / 2) / d) * uint32_t(step));

    if (q8 > 256 && value <= current)
        value = current + step;
    if (q8 < 256 && value >= current)
        value = current - step;

    return clamp(value, low, high);
}

// Predict whether maximum exposure can still reach the metering band.
// Use the same highlight protection as the ordinary exposure controller.
inline constexpr bool needsFlash(const Limits& l, Pair applied, const Stats& s) {
    return valid(l, applied) && validStats(s) && s.saturated * 100u < sites * 2u &&
           uint64_t(s.green) * l.maxLines * l.maxGain <
                   uint64_t(target - deadband) * applied.lines * applied.gain;
}

// 'applied' is the confirmed pair associated with this frame.
// The return value is a proposal, never an acknowledgement.
inline Decision decide(const Limits& l, Pair applied,
                       const Stats& s) {
    if (!valid(l, applied) || !validStats(s))
        return {applied, State::Invalid};

    // At least 2% of sampled CFA sites near saturation.
    const bool clipping = s.saturated * 100u >= sites * 2u;

    bool increase = false;
    uint32_t q8 = 256;

    if (clipping) {
        // Reduce by 25% or 50%, depending on clipping severity.
        q8 = s.saturated * 100u >= sites * 10u ? 128u : 192u;
    } else if (s.green < target - deadband) {
        increase = true;

        // Avoid division by zero and bound dark-frame response.
        const uint32_t g = s.green ? s.green : 1u;
        const uint32_t ratio = (target * 256u + g / 2) / g;
        q8 = ratio > 512u ? 512u : ratio;
    } else if (s.green > target + deadband) {
        const uint32_t ratio =
                (target * 256u + s.green / 2) / s.green;
        q8 = ratio < 128u ? 128u : ratio;
    } else {
        return {applied, State::Settled};
    }

    Pair next = applied;

    if (increase) {
        // Prefer collecting more photons to amplifying noise.
        if (applied.lines < l.maxLines) {
            next.lines = scaled(applied.lines, q8,
                                l.minLines, l.maxLines, lineStep);
        } else if (applied.gain < l.maxGain) {
            next.gain = scaled(applied.gain, q8,
                               minGain, l.maxGain, 1);
        } else {
            return {applied, State::DarkLimit};
        }

        return {next, State::Increasing};
    }

    // Remove amplification before shortening integration.
    if (applied.gain > minGain) {
        next.gain = scaled(applied.gain, q8,
                           minGain, l.maxGain, 1);
    } else if (applied.lines > l.minLines) {
        next.lines = scaled(applied.lines, q8,
                            l.minLines, l.maxLines, lineStep);
    } else {
        return {applied, State::BrightLimit};
    }

    return {next, State::Decreasing};
}

}  // namespace f21::ae
