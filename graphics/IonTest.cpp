// SPDX-License-Identifier: Apache-2.0
// Host test. Substitute DMA heap operations only. Exercise real descriptor ownership.
#include <cassert>
#include <cstdarg>
#include <cstring>
#include <sys/mman.h>
#include "Ion.cpp"

static int cached = -1;
static int uncached = -1;
static bool fail;

extern "C" int __wrap_open(const char* path, int flags, ...) {
    assert(flags == (O_RDONLY | O_CLOEXEC));
    int fd = memfd_create("test-heap", MFD_CLOEXEC);
    if (!strcmp(path, "/dev/dma_heap/system")) cached = fd;
    else {
        assert(!strcmp(path, "/dev/dma_heap/system-uncached"));
        uncached = fd;
    }
    return fd;
}

extern "C" int __wrap_ioctl(int fd, unsigned long op, ...) {
    assert(op == DMA_HEAP_IOCTL_ALLOC);
    va_list args;
    va_start(args, op);
    auto* req = va_arg(args, dma_heap_allocation_data*);
    va_end(args);
    assert(req->fd_flags == (O_RDWR | O_CLOEXEC) && req->heap_flags == 0);
    assert((req->len == 4096 && fd == cached) || (req->len == 8192 && fd == uncached));
    if (fail) {
        errno = ENOMEM;
        return -1;
    }
    int buf = memfd_create("test-buffer", MFD_CLOEXEC);
    assert(buf >= 0 && !ftruncate(buf, req->len));
    req->fd = buf;
    return 0;
}

int main() {
    int a = ion_open(), b = ion_open(), handle, copy, imported;
    assert(a >= 0 && b >= 0 && a != b);
    int fd = -1;
    int invalid = 0;
    assert(f21_ion_ioctl(a, 0xc0044901, &invalid) == -1 && errno == EINVAL);
    struct Query { uint32_t count, pad; uint64_t ptr; uint32_t reserved[2]; } q{};
    assert(!f21_ion_ioctl(a, 0xc0184908, &q) && q.count == 1);
    char data[52]{};
    q.ptr = reinterpret_cast<uintptr_t>(data);
    assert(!f21_ion_ioctl(a, 0xc0184908, &q) && !strcmp(data, "ion_system_heap"));
    assert(!ion_alloc_fd(b, 4096, 0, 1, 1, &fd));
    close(fd);
    fd = -1;
    for (unsigned mask : {0u, 0xc00u, 0x1000u, 0x2000u, 0x10000u, 0x20000u})
        assert(ion_alloc_fd(a, 4096, 4096, mask, 0, &fd) == -EOPNOTSUPP);
    assert(ion_alloc_fd(a, 0, 1, 0x400, 0, &fd) == -EINVAL);
    assert(ion_alloc_fd(a, 4096, 3, 0x400, 0, &fd) == -EINVAL);
    assert(ion_alloc_fd(a, 4096, 1, 0x400, 4, &fd) == -EOPNOTSUPP);
    fail = true;
    assert(ion_alloc_fd(a, 8192, 4096, 0x800, 0, &fd) == -ENOMEM);
    assert(fd == -1 && fcntl(uncached, F_GETFD) == -1);
    fail = false;
    assert(!ion_alloc_fd(a, 8192, 4096, 0x800, 0, &fd));
    assert(fcntl(uncached, F_GETFD) == -1 && lseek(fd, 0, SEEK_END) == 8192);
    close(fd);
    assert(!ion_alloc(b, 4096, 4096, 0x400, 3, &handle));
    assert(ion_share(a, handle, &fd) == -EINVAL);
    assert(!ion_share(b, handle, &fd) && fcntl(fd, F_GETFD) == FD_CLOEXEC);
    assert(!ion_import(a, fd, &imported));
    assert(!ion_free(b, handle) && ion_free(b, handle) == -EINVAL);
    assert(!ion_share(a, imported, &copy));
    assert(!ion_close(a) && ion_close(a) == -EBADF);
    assert(ion_free(a, imported) == -EBADF);
    char value;
    assert(pwrite(fd, "x", 1, 0) == 1 && pread(copy, &value, 1, 0) == 1 && value == 'x');
    close(copy);
    close(fd);
    assert(!ion_close(b));
}
