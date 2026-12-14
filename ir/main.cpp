// SPDX-License-Identifier: Apache-2.0
#include "Waveform.h"

#include <aidl/android/hardware/ir/BnConsumerIr.h>
#include <android-base/unique_fd.h>
#include <android/binder_manager.h>
#include <android/binder_process.h>
#include <fcntl.h>
#include <linux/spi/spidev.h>
#include <sys/ioctl.h>

#include <cerrno>
#include <string>

namespace f21 {
using aidl::android::hardware::ir::BnConsumerIr;
using aidl::android::hardware::ir::ConsumerIrFreqRange;
using ndk::ScopedAStatus;

class ConsumerIr final : public BnConsumerIr {
    ScopedAStatus getCarrierFreqs(std::vector<ConsumerIrFreqRange>* ranges) override {
        ranges->clear();
        for (auto carrier : carriers) {
            ConsumerIrFreqRange range;
            range.minHz = range.maxHz = carrier.hz;
            ranges->push_back(range);
        }
        return ScopedAStatus::ok();
    }

    ScopedAStatus transmit(int32_t hz, const std::vector<int32_t>& pattern) override {
        for (auto carrier : carriers) {
            if (carrier.hz != hz) continue;
            const auto bytes = encode(carrier, pattern);
            if (bytes.empty()) return ScopedAStatus::fromExceptionCode(EX_ILLEGAL_ARGUMENT);

            android::base::unique_fd fd(open("/dev/spidev3.0", O_RDWR | O_CLOEXEC));
            if (fd.get() < 0 || ioctl(fd.get(), SPI_IOC_WR_MAX_SPEED_HZ, &carrier.spiHz) < 0)
                return ScopedAStatus::fromServiceSpecificError(errno);

            spi_ioc_transfer tx{};
            tx.tx_buf = reinterpret_cast<uintptr_t>(bytes.data());
            tx.len = static_cast<uint32_t>(bytes.size());
            tx.speed_hz = carrier.spiHz;
            tx.bits_per_word = 8;
            tx.delay_usecs = 100;
            const int sent = ioctl(fd.get(), SPI_IOC_MESSAGE(1), &tx);
            if (sent != static_cast<int>(bytes.size()))
                return ScopedAStatus::fromServiceSpecificError(sent < 0 ? errno : EIO);
            return ScopedAStatus::ok();
        }
        return ScopedAStatus::fromExceptionCode(EX_UNSUPPORTED_OPERATION);
    }
};
}  // namespace f21

int main() {
    // Serialize SPI clock setup and transmission on the sole Binder thread.
    ABinderProcess_setThreadPoolMaxThreadCount(0);
    auto service = ndk::SharedRefBase::make<f21::ConsumerIr>();
    const auto name = std::string(f21::ConsumerIr::descriptor) + "/default";
    if (AServiceManager_addService(service->asBinder().get(), name.c_str()) != STATUS_OK) return 1;
    ABinderProcess_joinThreadPool();
    return 1;
}
