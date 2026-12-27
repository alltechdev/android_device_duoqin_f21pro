// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "F21Raw10.h"
#include <libyuv/scale.h>

namespace f21::raw10 {

// A single planar or flexible VGA stream covers the Aperture viewfinder.
// A JPEG, including a simultaneous shutter request, needs the full frame.
template <class Buffers>
inline bool vgaOnly(const Buffers& outputs) {
    if (outputs.size() != 1) return false;
    const auto& b = outputs.front();
    using Format = decltype(b.format);
    return b.width == 640 && b.height == 480 &&
           (b.format == Format::YCBCR_420_888 || b.format == Format::YV12);
}

#if defined(__aarch64__)
// Average four bilinear demosaic results in linear sensor space. The red
// site of a GR/BG quad is at the top right. Its separable weights are
// (1,3) horizontally and (3,1) vertically. Blue has the opposite phase.
inline uint16x8_t weighted(uint16x8_t center, uint16x8_t side,
                           uint16x8_t end, uint16x8_t corner) {
    uint16x8_t near = vmlaq_n_u16(side, center, 3);
    uint16x8_t far = vmlaq_n_u16(corner, end, 3);
    return vrshrq_n_u16(vmlaq_n_u16(far, near, 3), 4);
}

struct Quad {
    uint16x8_t r, g, b;
    Quad(const Row& t, const Row& u, const Row& v, const Row& w) {
        r = weighted(u.odd, u.left, w.odd, w.left);
        b = weighted(v.even, v.right, t.even, t.right);
        uint16x8_t outer = vaddq_u16(vaddq_u16(t.odd, u.right), vaddq_u16(v.left, w.even));
        g = vrshrq_n_u16(vmlaq_n_u16(outer, vaddq_u16(u.even, v.odd), 6), 4);
    }
};

// Select the fractional bits for both rows together. Each coordinate
// has six fractional bits and at most five integer bits.
inline uint8x16_t previewEncode(const Curve& curve, uint16x8_t p, uint16x8_t q) {
#if defined(__AARCH64EL__)
    uint16x8_t x = Curve::coordinate(p), y = Curve::coordinate(q);
    uint8x16_t i = vshrn_high_n_u16(vshrn_n_u16(x, 6), y, 6);
    uint8x16_t lo = vuzp1q_u8(vreinterpretq_u8_u16(x), vreinterpretq_u8_u16(y));
    uint8x16_t f = vandq_u8(lo, vdupq_n_u8(63));
    uint8x16_t delta = vqtbl2q_u8(curve.slope, i);
    uint16x8_t a = vmull_u8(vget_low_u8(f), vget_low_u8(delta));
    uint16x8_t b = vmull_high_u8(f, delta);
    return vqaddq_u8(vqtbl2q_u8(curve.base, i), vrshrn_high_n_u16(vrshrn_n_u16(a, 6), b, 6));
#else
    return curve.encode(p, q);
#endif
}

template <bool Front>
inline void halfRows(const Curves& lut, size_t width, const uint16_t* a,
                     const uint16_t* b, const uint16_t* c, const uint16_t* d,
                     const uint16_t* e, const uint16_t* f, uint8_t* y0, uint8_t* y1,
                     uint8_t* cb, uint8_t* cr) {
    for (size_t x = 0; x < width; x += 16) {
        Row t(a+x), u(b+x), v(c+x), w(d+x), z(e+x), last(f+x);
        // Reverse the rows within each quad for the front BG/GR mosaic.
        Quad p = Front ? Quad(w,v,u,t) : Quad(t,u,v,w);
        Quad q = Front ? Quad(last,z,w,v) : Quad(v,w,z,last);
        uint8x16_t r = previewEncode(lut.r, p.r, q.r);
        uint8x16_t g = previewEncode(lut.g, p.g, q.g);
        uint8x16_t blue = previewEncode(lut.b, p.b, q.b);
        vst1_u8(y0 + x/2, y8(vget_low_u8(r), vget_low_u8(g), vget_low_u8(blue)));
        vst1_u8(y1 + x/2, y8(vget_high_u8(r), vget_high_u8(g), vget_high_u8(blue)));
        auto total = [](uint8x16_t component) {
            uint16x8_t pairs = vpaddlq_u8(component);
            return vadd_u16(vget_low_u16(pairs), vget_high_u16(pairs));
        };
        uint16x4_t sr = total(r), sg = total(g), sb = total(blue);
        uint16x4_t k = vdup_n_u16(1024), ng = vsub_u16(k, sg);
        uint32x4_t u32 = vmlal_n_u16(vshll_n_u16(sb, 7), vsub_u16(k, sr), 43);
        uint32x4_t v32 = vmlal_n_u16(vshll_n_u16(sr, 7), ng, 107);
        u32 = vmlal_n_u16(u32, ng, 85);
        v32 = vmlal_n_u16(v32, vsub_u16(k, sb), 21);
        uint8x8_t uv = vqmovn_u16(vrshrn_high_n_u32(vrshrn_n_u32(u32, 10), v32, 10));
        uint32_t lower = vget_lane_u32(vreinterpret_u32_u8(uv), 0);
        uint32_t upper = vget_lane_u32(vreinterpret_u32_u8(uv), 1);
        __builtin_memcpy(cb + x/4, &lower, sizeof(lower));
        __builtin_memcpy(cr + x/4, &upper, sizeof(upper));
    }
}

// One table per eight samples, with the two input windows overlapping by
// twelve bytes. halfFrame has already required a multiple of 16 pixels.
inline void previewLine(const uint8_t* src, uint16_t* row, size_t width) {
#if defined(__AARCH64EL__)
    // Pair each site's packed tail with its high byte in a halfword.
    const uint8x16_t first = {4,0,4,1,4,2,4,3,9,5,9,6,9,7,9,8};
    const uint8x16_t second = {10,6,10,7,10,8,10,9,15,11,15,12,15,13,15,14};
    const int8x16_t shift = {6,0,4,0,2,0,0,0,6,0,4,0,2,0,0,0};
    for (size_t x = 0; x < width; x += 16, src += 20) {
        uint8x16_t a = vqtbl1q_u8(vld1q_u8(src), first);
        uint8x16_t b = vqtbl1q_u8(vld1q_u8(src+4), second);
        // Move only the selected low bits to 7:6. The upper byte stays
        // intact. Shifting each unsigned pair then gives the RAW10 code.
        uint16x8_t lo = vreinterpretq_u16_u8(vshlq_u8(a, shift));
        uint16x8_t hi = vreinterpretq_u16_u8(vshlq_u8(b, shift));
        vst1q_u16(row+x+1, vshrq_n_u16(lo, 6));
        vst1q_u16(row+x+9, vshrq_n_u16(hi, 6));
    }
    row[0] = row[2];
    row[width + 1] = row[width - 1];
#else
    unpack(src, row, width, false);
#endif
}

// The source frame and plane capacities belong to the provider. Reuse
// the top left of its native I420 working planes at their original strides.
inline int halfFrame(uint32_t format, const uint8_t* raw, size_t bytes,
                     size_t width, size_t height, uint8_t* y, size_t ys,
                     uint8_t* u, uint8_t* v, size_t cs, WhiteBalance wb = WhiteBalance::Off) {
    auto lut = daylightFor(format, width, height, wb);
    if (!lut || !raw || !y || !u || !v || bytes != width/4*5*height ||
        ys < width/2 || cs < width/4 || ys > SIZE_MAX/height || cs > SIZE_MAX/height ||
        width%16 || height%4) return -1;
    const size_t pitch = width + 2;
    std::unique_ptr<uint16_t[]> rows(new (std::nothrow) uint16_t[6*pitch]);
    if (!rows) return -1;
    auto line = [&](size_t j) { return rows.get() + (j%6)*pitch; };
    auto pair = format == V4L2_PIX_FMT_SBGGR10P ? halfRows<true> : halfRows<false>;
    size_t next = 0;
    for (size_t j = 0; j < height; j += 4) {
        while (next < height && next <= j+4) {
            previewLine(raw + next*(width/4*5), line(next), width);
            ++next;
        }
        pair(*lut, width, line(j ? j-1 : 1), line(j), line(j+1), line(j+2),
             line(j+3), line(j+4 < height ? j+4 : j+2),
             y + (j/2)*ys, y + (j/2+1)*ys, u + (j/4)*cs, v + (j/4)*cs);
    }
    return 0;
}

template <class Layout>
inline int preview(uint32_t format, const uint8_t* raw, size_t bytes,
                   size_t width, size_t height, const Layout& temp, const Layout& out,
                   WhiteBalance wb = WhiteBalance::Off) {
    auto plane = [](void* data) { return static_cast<uint8_t*>(data); };
    if (temp.chromaStep != 1 || out.chromaStep != 1 ||
        out.yStride < 640 || out.cStride < 320 ||
        halfFrame(format, raw, bytes, width, height, plane(temp.y), temp.yStride,
                  plane(temp.cb), plane(temp.cr), temp.cStride, wb) != 0) return -1;
    return libyuv::I420Scale(plane(temp.y), temp.yStride, plane(temp.cb), temp.cStride,
            plane(temp.cr), temp.cStride, width/2, height/2, plane(out.y), out.yStride,
            plane(out.cb), out.cStride, plane(out.cr), out.cStride,
            640, 480, libyuv::kFilterBilinear);
}
#endif

}  // namespace f21::raw10
