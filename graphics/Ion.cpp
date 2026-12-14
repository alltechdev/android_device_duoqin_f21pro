// SPDX-License-Identifier: Apache-2.0
// F21 PowerVR userspace uses the legacy ION ABI with integer handles.
#include <cerrno>
#include <climits>
#include <cstdint>
#include <cstring>
#include <fcntl.h>
#include <linux/dma-heap.h>
#include <map>
#include <mutex>
#include <sys/ioctl.h>
#include <unistd.h>

namespace {
// MT6761 mtk_ion.h and MTKGenericAlloc in gralloc.rogue.
constexpr unsigned kSystem = 1u;
constexpr unsigned kMultimedia = 1u << 10;
constexpr unsigned kFramebuffer = 1u << 11;
constexpr unsigned kCached = 1;
constexpr unsigned kNeedsSync = 2;

// Keep handles private to their client, distinct from process file descriptors.
struct Client {
    std::map<int, int> buffers;
    unsigned next = 1;
};
std::mutex lock;
std::map<int, Client> clients;

int retain(int fd, int buffer, int* handle) {
    if (buffer < 0) return -errno;
    std::lock_guard guard(lock);
    auto it = clients.find(fd);
    if (it == clients.end() || it->second.next > INT_MAX) {
        close(buffer);
        return it == clients.end() ? -EBADF : -ENOSPC;
    }
    auto& client = it->second;
    *handle = client.next++;
    client.buffers.emplace(*handle, buffer);
    return 0;
}
}  // namespace

extern "C" {
int ion_open() {
    int fd = open("/dev/dma_heap/system", O_RDONLY | O_CLOEXEC);
    if (fd < 0) return -errno;
    std::lock_guard guard(lock);
    clients.try_emplace(fd);
    return fd;
}

int ion_close(int fd) {
    std::lock_guard guard(lock);
    auto client = clients.find(fd);
    if (client == clients.end()) return -EBADF;
    for (auto& entry : client->second.buffers) close(entry.second);
    clients.erase(client);
    return close(fd) < 0 ? -errno : 0;
}

int ion_alloc_fd(int fd, size_t size, size_t alignment, unsigned mask, unsigned flags, int* out) {
    if (!out || !size || (alignment & (alignment - 1))) return -EINVAL;
    if (mask != kSystem && mask != kMultimedia && mask != kFramebuffer) return -EOPNOTSUPP;
    if (alignment > static_cast<size_t>(getpagesize()) || (flags & ~(kCached | kNeedsSync)))
        return -EOPNOTSUPP;
    std::lock_guard guard(lock);
    if (!clients.count(fd)) return -EBADF;
    bool cached = flags & kCached;
    int heap = cached ? fd : open("/dev/dma_heap/system-uncached", O_RDONLY | O_CLOEXEC);
    if (heap < 0) return -errno;
    dma_heap_allocation_data request{};
    request.len = size;
    request.fd_flags = O_RDWR | O_CLOEXEC;
    int status = ioctl(heap, DMA_HEAP_IOCTL_ALLOC, &request) < 0 ? -errno : 0;
    if (!cached) close(heap);
    if (!status) *out = request.fd;
    return status;
}

int ion_alloc(int fd, size_t size, size_t alignment, unsigned mask, unsigned flags, int* handle) {
    if (!handle) return -EINVAL;
    int buffer;
    int status = ion_alloc_fd(fd, size, alignment, mask, flags, &buffer);
    return status ? status : retain(fd, buffer, handle);
}

int ion_import(int fd, int share, int* handle) {
    if (!handle) return -EINVAL;
    return retain(fd, fcntl(share, F_DUPFD_CLOEXEC, 0), handle);
}

int ion_share(int fd, int handle, int* out) {
    if (!out) return -EINVAL;
    std::lock_guard guard(lock);
    auto client = clients.find(fd);
    if (client == clients.end()) return -EBADF;
    auto& buffers = client->second.buffers;
    auto it = buffers.find(handle);
    if (it == buffers.end()) return -EINVAL;
    int copy = fcntl(it->second, F_DUPFD_CLOEXEC, 0);
    if (copy < 0) return -errno;
    *out = copy;
    return 0;
}

int ion_free(int fd, int handle) {
    std::lock_guard guard(lock);
    auto client = clients.find(fd);
    if (client == clients.end()) return -EBADF;
    auto& buffers = client->second.buffers;
    auto it = buffers.find(handle);
    if (it == buffers.end()) return -EINVAL;
    int buffer = it->second;
    buffers.erase(it);
    return close(buffer) < 0 ? -errno : 0;
}
// gralloc.rogue probes the legacy FREE operation and queries the system
// heap directly. Keep these calls local to gralloc, never interpose libc.
int f21_ion_ioctl(int fd, unsigned request, void* arg) {
    struct Heap {
        char name[32];
        uint32_t type, id, reserved[3];
    };
    struct Query {
        uint32_t count, reserved;
        uint64_t heaps;
        uint32_t reserved1, reserved2;
    };
    static_assert(sizeof(Heap) == 52 && sizeof(Query) == 24);
    auto error = [](int code) { errno = code; return -1; };
    if (!arg) return error(EFAULT);
    if (request == _IOWR('I', 1, int)) {
        int status = ion_free(fd, *static_cast<int*>(arg));
        return status < 0 ? error(-status) : 0;
    }
    if (request != _IOWR('I', 8, Query)) return error(ENOTTY);
    std::lock_guard guard(lock);
    if (!clients.count(fd)) return error(EBADF);
    auto* query = static_cast<Query*>(arg);
    if (query->reserved || query->reserved1 || query->reserved2) return error(EINVAL);
    if (query->heaps) {
        if (!query->count || query->heaps > UINTPTR_MAX) return error(EINVAL);
        const Heap system{"ion_system_heap", 0, 0, {}};
        memcpy(reinterpret_cast<void*>(static_cast<uintptr_t>(query->heaps)), &system, sizeof(system));
    }
    query->count = 1;
    return 0;
}
}  // extern "C"
