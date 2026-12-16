// SPDX-License-Identifier: Apache-2.0

#include <cassert>
#include <cstdint>
#include <vector>

#include "F21Exposure.h"

namespace ae = f21::ae;

static_assert(ae::needsFlash(ae::rear, ae::defaults(ae::rear), {64, 0, 0}));
static_assert(!ae::needsFlash(ae::rear, {200, 16}, {64, 0, 0}));
static_assert(!ae::needsFlash(ae::rear, ae::defaults(ae::rear), {64, 300, 0}));
static_assert(!ae::needsFlash(ae::rear, {1982, 248}, {288, 0, 0}));
static_assert(ae::needsFlash(ae::rear, {1982, 248}, {287, 0, 0}));

constexpr unsigned W = 128;
constexpr unsigned H = 96;

using Raw = std::vector<uint8_t>;

static void put(Raw& raw, unsigned x, unsigned y, unsigned v) {
    assert(v <= 1023);

    const unsigned offset = y * (W / 4 * 5) + (x / 4) * 5;
    const unsigned k = x % 4;
    const unsigned shift = 2 * k;

    raw[offset + k] = static_cast<uint8_t>(v >> 2);
    raw[offset + 4] = static_cast<uint8_t>(
            (raw[offset + 4] & ~(3u << shift)) |
            ((v & 3u) << shift));
}

static Raw solid(unsigned value) {
    Raw raw(W / 4 * 5 * H, 0);

    for (unsigned y = 0; y < H; ++y)
        for (unsigned x = 0; x < W; ++x)
            put(raw, x, y, value);

    return raw;
}

static ae::Stats meter(const Raw& raw) {
    ae::Stats s{};

    const bool ok = ae::measure(V4L2_PIX_FMT_SRGGB10P,
                                raw.data(), raw.size(),
                                W, H, s);
    assert(ok);
    return s;
}

static void testPacking() {
    for (unsigned v : {0u, 1u, 2u, 3u, 319u, 320u,
                       321u, 999u, 1000u, 1023u}) {
        const auto s = meter(solid(v));

        assert(s.green == v);
        assert(s.saturated == (v >= ae::nearClip ? ae::sites : 0u));
        assert(s.floor == (v <= ae::nearFloor ? ae::sites : 0u));
    }
}

static void testBayerPhases() {
    const uint32_t formats[] = {
        V4L2_PIX_FMT_SRGGB10P,
        V4L2_PIX_FMT_SGRBG10P,
        V4L2_PIX_FMT_SGBRG10P,
        V4L2_PIX_FMT_SBGGR10P,
    };

    for (int red = 0; red < 4; ++red) {
        Raw raw(W / 4 * 5 * H, 0);

        for (unsigned y = 0; y < H; ++y) {
            for (unsigned x = 0; x < W; ++x) {
                const int k = int((y & 1) * 2 + (x & 1));
                const int phase = k ^ red;

                // R=1023, G1=301, G2=339, B=0.
                const unsigned values[] = {1023, 301, 339, 0};
                put(raw, x, y, values[phase]);
            }
        }

        ae::Stats s{};
        const bool ok = ae::measure(formats[red], raw.data(),
                                    raw.size(), W, H, s);
        assert(ok);
        assert(s.green == 320);
        assert(s.saturated == ae::tiles);
        assert(s.floor == ae::tiles);
    }
}

static void testBadInput() {
    const auto raw = solid(320);
    ae::Stats s{};

    constexpr auto fmt = V4L2_PIX_FMT_SRGGB10P;

    assert(!ae::measure(fmt, nullptr, raw.size(), W, H, s));
    assert(!ae::measure(0, raw.data(), raw.size(), W, H, s));
    assert(!ae::measure(fmt, raw.data(), raw.size() - 1, W, H, s));
    assert(!ae::measure(fmt, raw.data(), raw.size() + 1, W, H, s));
    assert(!ae::measure(fmt, raw.data(), raw.size(), W - 1, H, s));
    assert(!ae::measure(fmt, raw.data(), raw.size(), W, H - 1, s));
    assert(!ae::measure(fmt, raw.data(), raw.size(), 8196, H, s));
    assert(!ae::measure(fmt, raw.data(), raw.size(), W, 8194, s));
}

static void testSensor(const ae::Limits& l) {
    const ae::Pair lo{l.minLines, ae::minGain};
    const ae::Pair hi{l.maxLines, l.maxGain};

    const auto dark = meter(solid(0));
    const auto bright = meter(solid(1023));
    const auto middle = meter(solid(ae::target));

    // Stable scene: no gratuitous control changes.
    {
        const auto p = ae::defaults(l);
        const auto d = ae::decide(l, p, middle);

        assert(d.state == ae::State::Settled);
        assert(d.next == p);
    }

    // Dark scene: lengthen shutter before adding gain.
    {
        const auto d = ae::decide(l, lo, dark);

        assert(d.state == ae::State::Increasing);
        assert(d.next.lines == lo.lines * 2);
        assert(d.next.gain == lo.gain);
    }

    // Already at the maximum shutter: increase gain.
    {
        const ae::Pair p{l.maxLines, ae::minGain};
        const auto d = ae::decide(l, p, dark);

        assert(d.next.lines == l.maxLines);
        assert(d.next.gain == 32);
    }

    // Bright scene: reduce gain first.
    {
        const auto d = ae::decide(l, hi, bright);

        assert(d.state == ae::State::Decreasing);
        assert(d.next.lines == hi.lines);
        assert(d.next.gain == hi.gain / 2);
    }

    // Minimum gain: shorten shutter.
    {
        const ae::Pair p{l.maxLines, ae::minGain};
        const auto d = ae::decide(l, p, bright);

        assert(d.next.lines < p.lines);
        assert(d.next.lines % 2 == 0);
        assert(d.next.gain == ae::minGain);
    }

    // Dark average with substantial clipping: protect highlights.
    {
        const ae::Stats s{80, ae::sites / 4, 0};
        const auto d = ae::decide(l, hi, s);

        assert(d.state == ae::State::Decreasing);
        assert(d.next.gain < hi.gain);
    }

    // A single clipped site must not dominate a dark frame.
    {
        const ae::Stats s{80, 1, 0};
        const auto d = ae::decide(l, lo, s);

        assert(d.state == ae::State::Increasing);
    }

    // Transition from minimum exposure to persistent darkness.
    ae::Pair p = lo;

    for (unsigned i = 0; i < 32; ++i) {
        const auto d = ae::decide(l, p, dark);

        assert(ae::valid(l, d.next));
        assert(d.next.lines >= p.lines);
        assert(d.next.gain >= p.gain);

        if (d.state == ae::State::DarkLimit)
            break;

        assert(d.state == ae::State::Increasing);
        assert(d.next != p);
        p = d.next;  // Simulated successful control readback.
    }

    assert(p == hi);
    assert(ae::decide(l, p, dark).state == ae::State::DarkLimit);

    // Instant transition to persistent saturation.
    for (unsigned i = 0; i < 32; ++i) {
        const auto d = ae::decide(l, p, bright);

        assert(ae::valid(l, d.next));
        assert(d.next.lines <= p.lines);
        assert(d.next.gain <= p.gain);

        if (d.state == ae::State::BrightLimit)
            break;

        assert(d.state == ae::State::Decreasing);
        assert(d.next != p);
        p = d.next;
    }

    assert(p == lo);
    assert(ae::decide(l, p, bright).state == ae::State::BrightLimit);

    // Immediate reversal must not depend on stale integrator state.
    assert(ae::decide(l, p, dark).state == ae::State::Increasing);

    // Reject invalid control feedback rather than silently normalising.
    {
        const ae::Pair bad{l.minLines + 1, ae::minGain};
        assert(ae::decide(l, bad, dark).state == ae::State::Invalid);
    }
    for (int lines = l.minLines; lines <= l.maxLines; lines += 2) {
        for (int gain = ae::minGain; gain <= l.maxGain; ++gain) {
            const ae::Pair applied{lines, gain};
            for (auto sample : {dark, bright, ae::Stats{320, 0, 0}, ae::Stats{288, 246, 0}}) {
                auto d = ae::decide(l, applied, sample);
                assert(ae::valid(l, d.next));
                auto delta = d.next.lines * d.next.gain - lines * gain;
                assert((delta > 0) == (d.state == ae::State::Increasing));
                assert((delta < 0) == (d.state == ae::State::Decreasing));
            }
        }
    }
}
static void testPair(const ae::Limits& limits);
int main() {
    testPair(ae::front);
    testPair(ae::rear);
    testPacking();
    testBayerPhases();
    testBadInput();
    testSensor(ae::rear);
    testSensor(ae::front);
}

#include "F21SensorControls.h"

static void testPair(const ae::Limits& limits) {
    const auto pair = ae::defaults(limits);
    for (int fault = 0; fault <= 4; ++fault) {
        int calls = 0;
        auto mock = [&](unsigned long op, v4l2_ext_controls* controls) {
            assert(controls->count == 2 && controls->which == V4L2_CTRL_WHICH_CUR_VAL);
            assert(controls->controls[0].id == V4L2_CID_EXPOSURE);
            assert(controls->controls[1].id == V4L2_CID_ANALOGUE_GAIN);
            if (++calls == 1) {
                assert(op == VIDIOC_S_EXT_CTRLS);
                assert(controls->controls[0].value == pair.lines);
                assert(controls->controls[1].value == pair.gain);
                if (fault == 2) controls->controls[1].value--;
                return fault != 1;
            }
            assert(calls == 2 && op == VIDIOC_G_EXT_CTRLS);
            assert(controls->controls[0].value == -1 && controls->controls[1].value == -1);
            controls->controls[0].value = pair.lines + (fault == 4);
            controls->controls[1].value = pair.gain;
            return fault != 3;
        };
        assert(!ae::setPair(limits, {limits.maxLines + 2, pair.gain}, mock));
        assert(calls == 0);
        assert(ae::setPair(limits, pair, mock) == !fault);
        assert(calls == ((fault == 1 || fault == 2) ? 1 : 2));
    }
}
