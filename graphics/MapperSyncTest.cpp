// SPDX-License-Identifier: Apache-2.0
#include "MapperSync.h"
#include <cassert>
#include <vector>

struct Handle {
    int version = 12, numFds = 3, numInts = 46;
    int data[49] = {};
};

static std::vector<uint64_t> events;
static bool fail, failStart;
static bool mockSync(int fd, uint64_t flags) {
    assert(fd == 11);
    events.push_back(flags);
    return !fail && (!failStart || (flags & DMA_BUF_SYNC_END));
}

int main() {
    Handle h;
    h.data[0] = 10;
    h.data[1] = 11;
    h.data[2] = 12;
    h.data[43] = 1;
    h.data[44] = 2;
    h.data[46] = 2;
    assert(f21::imageFd(&h) == 11);
    auto invalid = h;
    invalid.numInts--;
    assert(f21::imageFd(&invalid) == -1);
    invalid = h;
    invalid.data[46]++;
    assert(f21::imageFd(&invalid) == -1);
    invalid = h;
    invalid.data[43] = 4;
    assert(f21::imageFd(&invalid) == -1);
    invalid = h;
    invalid.data[44] = 1;
    assert(f21::imageFd(&invalid) == -1);

    f21::ReadAccess<mockSync> access;
    assert(!access.begin(&h, -1, false));
    assert(access.begin(&h, 11, false));
    assert(access.begin(&h, 11, false));
    assert(!access.begin(&h, 11, true));
    assert(!access.reread(&h));
    assert(access.end(&h));
    assert(events.size() == 1);
    assert(access.end(&h));
    assert(events == std::vector<uint64_t>({DMA_BUF_SYNC_READ,
                                           DMA_BUF_SYNC_READ | DMA_BUF_SYNC_END}));
    events.clear();
    assert(access.begin(&h, 11, true));
    assert(access.reread(&h));
    assert(access.end(&h));
    assert(events == std::vector<uint64_t>({DMA_BUF_SYNC_RW, DMA_BUF_SYNC_RW | DMA_BUF_SYNC_END,
                                           DMA_BUF_SYNC_RW, DMA_BUF_SYNC_RW | DMA_BUF_SYNC_END}));
    fail = true;
    assert(!access.begin(&h, 11, false));
    fail = false;
    assert(access.begin(&h, 11, false));
    fail = true;
    assert(!access.end(&h));
    assert(access.end(&h)); // No retained state after the failed END.

    fail = false;
    for (bool retry : {false, true}) {
        events.clear();
        assert(access.begin(&h, 11, false));
        failStart = true;
        assert(!access.reread(&h));
        assert(!access.begin(&h, 11, false));
        assert(events.size() == 3);
        failStart = false;
        if (retry) {
            assert(access.reread(&h));
            assert(events.at(3) == DMA_BUF_SYNC_READ);
        }
        assert(access.end(&h));
        assert(events.size() == (retry ? 5u : 3u));
    }
}
