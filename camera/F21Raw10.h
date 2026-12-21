// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <linux/videodev2.h>
#include <stddef.h>
#include <stdint.h>
#include <array>
#include <cmath>
#if defined(__aarch64__)
#include <arm_neon.h>
#endif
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
    size_t x = 0;
#if defined(__aarch64__)
    if (!subtractBlack) {
        // Read exactly 20 input bytes for each 16 pixels. The two loads
        // overlap, so the final group never reads past the packed row.
        const uint8x16_t upper = {0,1,2,3,5,6,7,8,10,11,12,13,15,28,29,30};
        const uint8x16_t lower = {4,4,4,4,9,9,9,9,14,14,14,14,31,31,31,31};
        const int8x16_t shift = {0,-2,-4,-6,0,-2,-4,-6,0,-2,-4,-6,0,-2,-4,-6};
        for (; x + 16 <= width; x += 16, src += 20) {
            uint8x16x2_t srcs = {{vld1q_u8(src), vld1q_u8(src+4)}};
            uint8x16_t high = vqtbl2q_u8(srcs, upper);
            uint8x16_t low = vandq_u8(vshlq_u8(vqtbl2q_u8(srcs, lower), shift), vdupq_n_u8(3));
            vst1q_u16(row+x+1, vaddw_u8(vshll_n_u8(vget_low_u8(high), 2), vget_low_u8(low)));
            vst1q_u16(row+x+9, vaddw_high_u8(vshll_high_n_u8(high, 2), low));
        }
    }
#endif
    for (; x < width; x += 4, src += 5) {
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

// F21 fixed daylight reference. The two native RAW10 streams use different
// CFA phases and spectral responses. No state is shared across frames.
// Apply the measured black floor after linear interpolation, then the
// lens-specific D65 reference and Camera2 sRGB transfer before JFIF.
// Keep ten-bit precision in units of 1/4 of an 8-bit output code.
struct Daylight {
    uint16_t r[1024], g[1024], b[1024];

    static uint16_t encode(unsigned sample, unsigned gain, unsigned unity) {
        if (sample <= 64) return 0;
        double linear = double(sample - 64) * gain / (959.0 * unity);
        if (linear >= 1.0) return 1020;
        double srgb = linear <= 0.0031308 ? 12.92 * linear
                                           : 1.055 * std::pow(linear, 1.0 / 2.4) - 0.055;
        return static_cast<uint16_t>(srgb * 1020.0 + 0.5);
    }

    Daylight(unsigned red, unsigned green, unsigned blue) {
        for (unsigned i = 0; i < 1024; ++i) {
            r[i] = encode(i, red, green);
            g[i] = encode(i, green, green);
            b[i] = encode(i, blue, green);
        }
    }

    RGB apply(RGB c) const { return {r[c.r], g[c.g], b[c.b]}; }
};

#if defined(__aarch64__)
// Native F21 modes have widths divisible by 16. Keep the two native CFA
// phases, mirrored borders, and rounded linear demosaic. The front has
// the opposite row order, so swap input and output rows together.
struct Curve {
    uint8x16x2_t base, slope;

    Curve(unsigned channel, unsigned green) {
        uint8_t values[32] = {}, differences[32] = {};
        // Four raw codes per interval in deep shadows, then 16, then 64.
        for (unsigned i = 0; i <= 30; ++i) {
            unsigned x = i < 8 ? 4*i : i < 18 ? 32 + 16*(i-8) : 192 + 64*(i-18);
            values[i] = (Daylight::encode(64+x, channel, green) + 2) / 4;
            if (i) {
                differences[i-1] = values[i] - values[i-1];
                // Extend the final partial interval through the clip point.
                // Saturating addition then caps only samples at full white.
                if (values[i] == 255 && values[i-1] < 255) {
                    double span = 959.0 * green / channel - (x - 64);
                    differences[i-1] = static_cast<uint8_t>((255 - values[i-1]) * 64.0 / span + 0.5);
                }
            }
        }
        base = vld1q_u8_x2(values);
        slope = vld1q_u8_x2(differences);
    }

    static uint16x8_t coordinate(uint16x8_t raw) {
        uint16x8_t x = vqsubq_u16(raw, vdupq_n_u16(64));
        uint16x8_t u = vmlaq_n_u16(x, vminq_u16(x, vdupq_n_u16(192)), 3);
        return vmlaq_n_u16(u, vminq_u16(x, vdupq_n_u16(32)), 12);
    }

    uint8x16_t encode(uint16x8_t even, uint16x8_t odd) const {
        uint16x8_t x = coordinate(even), y = coordinate(odd);
        uint8x16_t i = vshrn_high_n_u16(vshrn_n_u16(x, 6), y, 6);
        uint8x16_t f = vandq_u8(vmovn_high_u16(vmovn_u16(x), y), vdupq_n_u8(63));
        uint8x16_t delta = vqtbl2q_u8(slope, i);
        uint16x8_t a = vmull_u8(vget_low_u8(f), vget_low_u8(delta));
        uint16x8_t b = vmull_high_u8(f, delta);
        return vqaddq_u8(vqtbl2q_u8(base, i), vrshrn_high_n_u16(vrshrn_n_u16(a, 6), b, 6));
    }
};

struct Curves {
    Curve r, g, b;
    Curves(unsigned red, unsigned green, unsigned blue)
        : r(red, green), g(green, green), b(blue, green) {}
};

inline uint16x8_t four(uint16x8_t a, uint16x8_t b, uint16x8_t c, uint16x8_t d) {
    return vrshrq_n_u16(vaddq_u16(vaddq_u16(a, b), vaddq_u16(c, d)), 2);
}

inline uint8x8_t y8(uint8x8_t r, uint8x8_t g, uint8x8_t b) {
    uint16x8_t y = vmull_u8(r, vdup_n_u8(77));
    y = vmlal_u8(y, g, vdup_n_u8(150));
    y = vmlal_u8(y, b, vdup_n_u8(29));
    return vrshrn_n_u16(y, 8);
}

inline void storeY(uint8_t* dst, uint8x16_t r, uint8x16_t g, uint8x16_t b) {
    uint8x8x2_t y;
    y.val[0] = y8(vget_low_u8(r), vget_low_u8(g), vget_low_u8(b));
    y.val[1] = y8(vget_high_u8(r), vget_high_u8(g), vget_high_u8(b));
    vst2_u8(dst, y);
}

inline uint16x8_t sum4(uint8x16_t a, uint8x16_t b) {
    return vaddq_u16(vaddl_u8(vget_low_u8(a), vget_high_u8(a)),
                     vaddl_u8(vget_low_u8(b), vget_high_u8(b)));
}

template <unsigned A, unsigned B>
inline uint8x8_t chroma(uint16x8_t pos, uint16x8_t neg1, uint16x8_t neg2) {
    static_assert(A + B == 128);
    uint32x4_t l = vshll_n_u16(vget_low_u16(pos), 7);
    uint32x4_t h = vshll_high_n_u16(pos, 7);
    l = vmlal_n_u16(l, vget_low_u16(neg1), A);
    h = vmlal_high_n_u16(h, neg1, A);
    l = vmlal_n_u16(l, vget_low_u16(neg2), B);
    h = vmlal_high_n_u16(h, neg2, B);
    return vqmovn_u16(vrshrn_high_n_u32(vrshrn_n_u32(l, 10), h, 10));
}

struct Row {
    uint16x8_t left, even, odd, right;
    explicit Row(const uint16_t* p) {
        uint16x8x2_t a = vld2q_u16(p), b = vld2q_u16(p + 2);
        left = a.val[0]; even = a.val[1]; odd = b.val[0]; right = b.val[1];
    }
};

inline void nativeRows(const Curves& lut, size_t width,
                       const uint16_t* a, const uint16_t* b,
                       const uint16_t* c, const uint16_t* d,
                       uint8_t* __restrict y0, uint8_t* __restrict y1,
                       uint8_t* __restrict cb, uint8_t* __restrict cr) {
    for (size_t x = 0; x < width; x += 16) {
        Row t(a+x), u(b+x), v(c+x), w(d+x);
        uint8x16_t r0 = lut.r.encode(vrhaddq_u16(u.left, u.odd), u.odd);
        uint8x16_t r1 = lut.r.encode(four(u.left, u.odd, w.left, w.odd), vrhaddq_u16(u.odd, w.odd));
        uint8x16_t g0 = lut.g.encode(u.even, four(u.even, u.right, t.odd, v.odd));
        uint8x16_t g1 = lut.g.encode(four(v.left, v.odd, u.even, w.even), v.odd);
        uint8x16_t b0 = lut.b.encode(vrhaddq_u16(t.even, v.even), four(t.even, t.right, v.even, v.right));
        uint8x16_t b1 = lut.b.encode(v.even, vrhaddq_u16(v.even, v.right));
        storeY(y0+x, r0, g0, b0);
        storeY(y1+x, r1, g1, b1);
        uint16x8_t sr = sum4(r0, r1), sg = sum4(g0, g1), sb = sum4(b0, b1);
        uint16x8_t k = vdupq_n_u16(1024), ng = vsubq_u16(k, sg);
        vst1_u8(cb+x/2, (chroma<43,85>(sb, vsubq_u16(k, sr), ng)));
        vst1_u8(cr+x/2, (chroma<107,21>(sr, ng, vsubq_u16(k, sb))));
    }
}
#endif

#if defined(__aarch64__)
using Transfer = Curves;
#else
using Transfer = Daylight;
#endif
// Stable Camera2 AWB values. OFF retains the original fixed D65 transfer.
// AUTO is a separate algorithm and is not implemented by the preset table.
enum class WhiteBalance : uint8_t {
    Off = 0, Incandescent = 2, Fluorescent, WarmFluorescent, Daylight,
    CloudyDaylight, Twilight, Shade
};

inline constexpr bool supportedWhiteBalance(uint8_t mode) {
    return mode == 0 || (mode >= 2 && mode <= 8);
}

template <unsigned RearR, unsigned RearB, unsigned FrontR, unsigned FrontB>
inline const Transfer* fixedWhiteBalance(bool rear) {
    // Each immutable curve is constructed only when that lens and preset
    // are requested. Concurrent and offline sessions share no mutable state.
    if (rear) {
        static const Transfer curve(RearR, 512, RearB);
        return &curve;
    }
    static const Transfer curve(FrontR, 512, FrontB);
    return &curve;
}

inline const Transfer* daylightFor(uint32_t format, size_t width, size_t height,
                                   WhiteBalance mode = WhiteBalance::Off) {
    const bool rear = format == V4L2_PIX_FMT_SGRBG10P && width == 2592 && height == 1944;
    const bool front = format == V4L2_PIX_FMT_SBGGR10P && width == 1600 && height == 1200;
    if (!rear && !front) return nullptr;
    // SP5508 and SP2507/OV02B10 NVRAM default preset gains, indexed through
    // the stock HAL's Camera2-to-3A mapping. Green is unity (512).
    switch (mode) {
        case WhiteBalance::Off:             return fixedWhiteBalance<790,641,798,609>(rear);
        case WhiteBalance::Incandescent:    return fixedWhiteBalance<499,1092,499,961>(rear);
        case WhiteBalance::Fluorescent:     return fixedWhiteBalance<728,817,718,769>(rear);
        case WhiteBalance::WarmFluorescent: return fixedWhiteBalance<531,1156,526,1019>(rear);
        case WhiteBalance::Daylight:        return fixedWhiteBalance<772,673,806,623>(rear);
        case WhiteBalance::CloudyDaylight:  return fixedWhiteBalance<823,627,893,568>(rear);
        case WhiteBalance::Twilight:        return fixedWhiteBalance<665,795,661,745>(rear);
        case WhiteBalance::Shade:           return fixedWhiteBalance<878,584,958,533>(rear);
    }
    return nullptr;
}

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
                    uint8_t* __restrict u, uint8_t* __restrict v, const Transfer* daylight) {
#if defined(__aarch64__)
    if (daylight) {
        if constexpr (Red == 1) nativeRows(*daylight, width, a, b, c, d, y0, y1, u, v);
        if constexpr (Red == 3) nativeRows(*daylight, width, d, c, b, a, y1, y0, u, v);
        return;
    }
#endif
    for (size_t x = 0; x < width; x += 2) {
        RGB p = interpolate<Red>(a+x, b+x, c+x);
        RGB q = interpolate<Red^1>(a+x+1, b+x+1, c+x+1);
        RGB r = interpolate<Red^2>(b+x, c+x, d+x);
        RGB s = interpolate<Red^3>(b+x+1, c+x+1, d+x+1);
#if !defined(__aarch64__)
        if (daylight) {
            p = daylight->apply(p);
            q = daylight->apply(q);
            r = daylight->apply(r);
            s = daylight->apply(s);
        }
#endif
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
                  uint8_t* u, uint8_t* v, size_t cs, bool subtractBlack = false,
                  raw10::WhiteBalance wb = raw10::WhiteBalance::Off) {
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
    // Preserve the explicit pedestal-only experiment without double correction.
    const auto* daylight = subtractBlack ? nullptr : raw10::daylightFor(format, width, height, wb);
    if (!daylight && wb != raw10::WhiteBalance::Off) return -1;
    raw10::unpack(raw, line(0), width, subtractBlack);
    for (size_t j = 0; j < height; j += 2) {
        raw10::unpack(raw + (j+1)*stride, line(j+1), width, subtractBlack);
        if (j+2 < height)
            raw10::unpack(raw + (j+2)*stride, line(j+2), width, subtractBlack);
        convert(width, line(j ? j-1 : 1), line(j), line(j+1), line(j+2 < height ? j+2 : j),
                y + j*ys, y + (j+1)*ys, u + (j/2)*cs, v + (j/2)*cs, daylight);
    }
    return 0;
}

}  // namespace f21
