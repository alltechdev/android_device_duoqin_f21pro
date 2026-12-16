// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <cerrno>
#include <cstdint>
#include <linux/dma-buf.h>
#include <map>
#include <mutex>
#include <sys/ioctl.h>

namespace f21 {

// Both F21 gralloc ABIs put the GED descriptor first. One role per
// subsequent fd identifies the image (1), metadata (2) or reserved area (4).
// The YUV plane count is unrelated to the number of buffer descriptors.
template<class Handle>
int imageFd(const Handle* handle) {
    if (!handle || handle->version != 12 || handle->numFds < 2 || handle->numFds > 4 ||
        handle->numInts != 49 - handle->numFds || handle->data[46] != handle->numFds - 1)
        return -1;
    int fd = -1;
    for (int i = 0; i < handle->numFds - 1; ++i) {
        if (handle->data[43 + i] != 1) continue;
        if (fd >= 0 || handle->data[i + 1] < 0) return -1;
        fd = handle->data[i + 1];
    }
    return fd;
}

inline bool syncBuffer(int fd, uint64_t flags) {
    dma_buf_sync sync{flags};
    int rc;
    do {
        rc = ioctl(fd, DMA_BUF_IOCTL_SYNC, &sync);
    } while (rc < 0 && (errno == EINTR || errno == EAGAIN));
    return rc == 0;
}

// The mapper owns imported descriptors until freeBuffer. Never hold this
// mutex across a call into the vendor mapper or a client callback.
template<bool (*Sync)(int, uint64_t) = syncBuffer>
class ReadAccess {
    struct State { int fd; uint64_t access; unsigned readers; bool active; };
    std::mutex mutex;
    std::map<void*, State> locks;

public:
    bool begin(void* buffer, int fd, bool write) {
        if (fd < 0) return false;
        std::lock_guard guard(mutex);
        auto it = locks.find(buffer);
        if (it != locks.end()) {
            if (!it->second.active || write || it->second.access != DMA_BUF_SYNC_READ || it->second.fd != fd)
                return false;
            ++it->second.readers;
            return true;
        }
        uint64_t access = write ? DMA_BUF_SYNC_RW : DMA_BUF_SYNC_READ;
        if (!Sync(fd, DMA_BUF_SYNC_START | access)) return false;
        locks.emplace(buffer, State{fd, access, 1, true});
        return true;
    }

    bool end(void* buffer) {
        std::lock_guard guard(mutex);
        auto it = locks.find(buffer);
        if (it == locks.end() || --it->second.readers) return true;
        bool ok = !it->second.active || Sync(it->second.fd, DMA_BUF_SYNC_END | it->second.access);
        locks.erase(it);
        return ok;
    }

    bool reread(void* buffer) {
        std::lock_guard guard(mutex);
        auto it = locks.find(buffer);
        if (it == locks.end()) return true;
        State& state = it->second;
        // A second reader may still be touching the mapped image.
        if (state.readers != 1) return false;
        if (state.active && !Sync(state.fd, DMA_BUF_SYNC_END | state.access))
            return false;
        state.active = Sync(state.fd, DMA_BUF_SYNC_START | state.access);
        return state.active;
    }
};
}  // namespace f21
