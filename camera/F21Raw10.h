// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <linux/videodev2.h>
#include <stddef.h>
#include <stdint.h>
#include <array>
#include <memory>
#include <new>

namespace f21 {

// Index of red in the top-left 2x2 tile, in raster order.
// Only standard MIPI packed Bayer data is handled here.
inline int redIndex(uint32_t format) {
    switch (format) {
        case V4L2_PIX_FMT_SRGGB10P: return 0;
        case V4L2_PIX_FMT_SGRBG10P: return 1;
        case V4L2_PIX_FMT_SGBRG10P: return 2;
        case V4L2_PIX_FMT_SBGGR10P: return 3;
        default: return -1;
    }
}

namespace raw10 {

// Experimental pedestal correction, before interpolation. Map 64..1023
// onto 0..1023 with nearest-integer rounding. No white balance or gamma.
inline constexpr unsigned subtract64(unsigned value) {
    return value <= 64 ? 0 : ((value - 64) * 1023 + 479) / 959;
}

inline void unpack(const uint8_t* src, uint16_t* row, size_t width, bool subtractBlack) {
    for (size_t x = 0; x < width; x += 4, src += 5) {
        unsigned low = src[4];
        for (unsigned i = 0; i < 4; ++i) {
            unsigned value = (src[i] << 2) | ((low >> (2*i)) & 3);
            row[x + 1 + i] = subtractBlack ? subtract64(value) : value;
        }
    }
    // Reflect one pixel at either end to preserve the Bayer phase.
    row[0] = row[2];
    row[width + 1] = row[width - 1];
}

struct RGB { unsigned r, g, b; };

template <int Phase>
inline RGB interpolate(const uint16_t* top, const uint16_t* row, const uint16_t* bottom) {
    unsigned center = row[1];
    unsigned h = row[0] + row[2], v = top[1] + bottom[1];
    if constexpr (Phase == 0 || Phase == 3) {
        unsigned diag = (top[0] + top[2] + bottom[0] + bottom[2] + 2) >> 2;
        unsigned green = (h + v + 2) >> 2;
        return Phase == 0 ? RGB{center, green, diag} : RGB{diag, green, center};
    }
    h = (h + 1) >> 1;
    v = (v + 1) >> 1;
    return Phase == 1 ? RGB{h, center, v} : RGB{v, center, h};
}

inline uint8_t clamp(unsigned n) { return n > 255 ? 255 : n; }

inline uint8_t luma(RGB c) {
    return clamp((77*c.r + 150*c.g + 29*c.b + 512) >> 10);
}

// Full-range BT.601. Specialize once per pair of rows, keeping the four
// Bayer phases constant inside the pixel loop.
template <int Red>
inline void convert(size_t width, const uint16_t* a, const uint16_t* b,
                    const uint16_t* c, const uint16_t* d,
                    uint8_t* __restrict y0, uint8_t* __restrict y1,
                    uint8_t* __restrict u, uint8_t* __restrict v) {
    for (size_t x = 0; x < width; x += 2) {
        RGB p = interpolate<Red>(a+x, b+x, c+x);
        RGB q = interpolate<Red^1>(a+x+1, b+x+1, c+x+1);
        RGB r = interpolate<Red^2>(b+x, c+x, d+x);
        RGB s = interpolate<Red^3>(b+x+1, c+x+1, d+x+1);
        y0[x] = luma(p);
        y0[x+1] = luma(q);
        y1[x] = luma(r);
        y1[x+1] = luma(s);
        unsigned sr = p.r + q.r + r.r + s.r;
        unsigned sg = p.g + q.g + r.g + s.g;
        unsigned sb = p.b + q.b + r.b + s.b;
        constexpr unsigned bias = 128 * 4096 + 2048;
        u[x/2] = clamp((bias + 128*sb - 43*sr - 85*sg) >> 12);
        v[x/2] = clamp((bias + 128*sr - 107*sg - 21*sb) >> 12);
    }
}
}  // namespace raw10

// Caller owns distinct I420 planes allocated for width x height at these strides.
inline int toI420(uint32_t format, const uint8_t* raw, size_t bytes,
                  size_t width, size_t height, uint8_t* y, size_t ys,
                  uint8_t* u, uint8_t* v, size_t cs, bool subtractBlack = false) {
    const int red = redIndex(format);
    if (red < 0 || !raw || !y || !u || !v ||
        width < 4 || width > 8192 || width % 4 ||
        height < 2 || height > 8192 || height % 2 ||
        ys < width || cs < width / 2 || ys > SIZE_MAX / height ||
        cs > SIZE_MAX / height || bytes != (width / 4 * 5) * height) return -1;

    // A 2x2 output tile needs two source rows and one neighbour on each side.
    // Roll four padded rows, unpacking each input pixel exactly once.
    const size_t stride = width / 4 * 5;
    const size_t pitch = width + 2;
    std::unique_ptr<uint16_t[]> scratch(new (std::nothrow) uint16_t[4 * pitch]);
    if (!scratch) return -1;
    auto line = [&](size_t index) { return scratch.get() + (index % 4) * pitch; };
    constexpr auto converters = std::array{raw10::convert<0>, raw10::convert<1>,
                                            raw10::convert<2>, raw10::convert<3>};
    auto convert = converters[red];
    raw10::unpack(raw, line(0), width, subtractBlack);
    for (size_t j = 0; j < height; j += 2) {
        raw10::unpack(raw + (j+1)*stride, line(j+1), width, subtractBlack);
        if (j+2 < height)
            raw10::unpack(raw + (j+2)*stride, line(j+2), width, subtractBlack);
        convert(width, line(j ? j-1 : 1), line(j), line(j+1), line(j+2 < height ? j+2 : j),
                y + j*ys, y + (j+1)*ys, u + (j/2)*cs, v + (j/2)*cs);
    }
    return 0;
}

}  // namespace f21
