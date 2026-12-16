// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <cstddef>
#include <cstdint>
#include <cstring>
#include <optional>

namespace f21::sensors {

enum class Channel { Light, Proximity };

struct Sample {
    int64_t timestampNs;
    int32_t value;
};

// Both MT6761 scan masks place the BOOTTIME timestamp at byte 8. Light
// has four padding bytes. Proximity has the calibration ADC count followed
// by the near/far result used by MediaTek alspshub's ps_data_report_t().
class OnChange {
  public:
    explicit OnChange(Channel channel) : channel_(channel) {}

    void activate(int64_t nowNs) {
        earliestNs_ = nowNs;
        last_.reset();
    }

    void disable() { earliestNs_.reset(); }

    // A steady light level can leave the FIFO silent on activation.
    // Seed once with the request start time, never overwrite a FIFO report.
    std::optional<Sample> initialLight(int32_t level, int64_t requestNs) {
        if (channel_ != Channel::Light || !earliestNs_ || last_ || level < 0 ||
            requestNs <= 0 || requestNs < *earliestNs_) return std::nullopt;
        earliestNs_ = requestNs;
        last_ = level;
        return Sample{requestNs, level};
    }

    std::optional<Sample> consume(const void* bytes, size_t length, int64_t nowNs) {
        static_assert(__BYTE_ORDER__ == __ORDER_LITTLE_ENDIAN__);
        if (!earliestNs_ || !bytes || length != 16) return std::nullopt;
        const auto* scan = static_cast<const uint8_t*>(bytes);
        Sample s;
        std::memcpy(&s.timestampNs, scan + 8, sizeof(s.timestampNs));
        std::memcpy(&s.value, scan + (channel_ == Channel::Light ? 0 : 4), sizeof(s.value));
        if (s.timestampNs < *earliestNs_ || s.timestampNs > nowNs || s.timestampNs <= 0 ||
            s.value < 0 || (channel_ == Channel::Proximity && s.value > 1)) {
            return std::nullopt;
        }
        earliestNs_ = s.timestampNs;
        if (last_ == s.value) return std::nullopt;
        last_ = s.value;
        return s;
    }

  private:
    const Channel channel_;
    std::optional<int64_t> earliestNs_;
    std::optional<int32_t> last_;
};

}  // namespace f21::sensors
