// SPDX-License-Identifier: Apache-2.0
#include <android/hardware/graphics/mapper/4.0/IMapper.h>
#include <dlfcn.h>
#include <log/log.h>
#include <utility>

#include "MapperSync.h"

namespace {
using android::hardware::graphics::mapper::V4_0::Error;
using android::hardware::graphics::mapper::V4_0::IMapper;
using android::hardware::hidl_handle;
using android::hardware::hidl_vec;
using android::hardware::Return;

// A signaled acquire fence establishes completion, but does not invalidate
// CPU cache lines left over from an earlier read of the same PowerVR buffer.
class Mapper final : public IMapper {
    const android::sp<IMapper> impl;
    f21::ReadAccess<> reads;

public:
    explicit Mapper(android::sp<IMapper> mapper) : impl(std::move(mapper)) {}

    Return<void> lock(void* buffer, uint64_t usage, const Rect& region,
                      const hidl_handle& fence, lock_cb cb) override {
        // Leave write-only operations and their vendor flush path alone.
        if (!(usage & 0xf)) return impl->lock(buffer, usage, region, fence, cb);
        Error error = Error::NO_RESOURCES;
        void* data = nullptr;
        auto result = impl->lock(buffer, usage, region, fence, [&](Error e, void* ptr) {
            error = e;
            data = ptr;
        });
        if (!result.isOk()) return result;
        if (error == Error::NONE &&
            !reads.begin(buffer, f21::imageFd(static_cast<native_handle_t*>(buffer)), usage & 0xf0)) {
            ALOGE("F21 mapper could not synchronize CPU read");
            auto rollback = impl->unlock(buffer, [](Error, const hidl_handle&) {});
            if (!rollback.isOk()) return rollback;
            error = Error::NO_RESOURCES;
            data = nullptr;
        }
        cb(error, data);
        return {};
    }

    Return<void> unlock(void* buffer, unlock_cb cb) override {
        const bool ok = reads.end(buffer);
        return impl->unlock(buffer, [&](Error error, const hidl_handle& fence) {
            cb(!ok && error == Error::NONE ? Error::NO_RESOURCES : error, fence);
        });
    }

    Return<Error> rereadLockedBuffer(void* buffer) override {
        auto result = impl->rereadLockedBuffer(buffer);
        if (result.isOk() && result == Error::NONE && !reads.reread(buffer))
            return Error::NO_RESOURCES;
        return result;
    }

    Return<void> flushLockedBuffer(void* b, flushLockedBuffer_cb cb) override {
        return impl->flushLockedBuffer(b, cb);
    }
    Return<void> createDescriptor(const BufferDescriptorInfo& info, createDescriptor_cb cb) override {
        return impl->createDescriptor(info, cb);
    }
    Return<void> importBuffer(const hidl_handle& h, importBuffer_cb cb) override {
        return impl->importBuffer(h, cb);
    }
    Return<Error> freeBuffer(void* b) override { return impl->freeBuffer(b); }
    Return<Error> validateBufferSize(void* b, const BufferDescriptorInfo& info, uint32_t stride) override {
        return impl->validateBufferSize(b, info, stride);
    }
    Return<void> getTransportSize(void* b, getTransportSize_cb cb) override {
        return impl->getTransportSize(b, cb);
    }
    Return<void> isSupported(const BufferDescriptorInfo& info, isSupported_cb cb) override {
        return impl->isSupported(info, cb);
    }
    Return<void> get(void* b, const MetadataType& type, get_cb cb) override {
        return impl->get(b, type, cb);
    }
    Return<Error> set(void* b, const MetadataType& type, const hidl_vec<uint8_t>& data) override {
        return impl->set(b, type, data);
    }
    Return<void> getFromBufferDescriptorInfo(const BufferDescriptorInfo& info,
            const MetadataType& type, getFromBufferDescriptorInfo_cb cb) override {
        return impl->getFromBufferDescriptorInfo(info, type, cb);
    }
    Return<void> listSupportedMetadataTypes(listSupportedMetadataTypes_cb cb) override {
        return impl->listSupportedMetadataTypes(cb);
    }
    Return<void> dumpBuffer(void* b, dumpBuffer_cb cb) override { return impl->dumpBuffer(b, cb); }
    Return<void> dumpBuffers(dumpBuffers_cb cb) override { return impl->dumpBuffers(cb); }
    Return<void> getReservedRegion(void* b, getReservedRegion_cb cb) override {
        return impl->getReservedRegion(b, cb);
    }
};
}  // namespace

extern "C" IMapper* HIDL_FETCH_IMapper(const char* name) {
    using Factory = IMapper* (*)(const char*);
    static void* library = dlopen("libf21_mtk_mapper.so", RTLD_NOW | RTLD_LOCAL);
    if (!library) return nullptr;
    static auto factory = reinterpret_cast<Factory>(dlsym(library, "HIDL_FETCH_IMapper"));
    if (!factory) return nullptr;
    android::sp<IMapper> vendor = factory(name);
    return vendor ? new Mapper(std::move(vendor)) : nullptr;
}
