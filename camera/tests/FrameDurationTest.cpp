// SPDX-License-Identifier: Apache-2.0
#include "../F21Profile.h"

#include <cassert>
#include <future>
#include <iostream>

using namespace std::chrono_literals;
using f21::FramePeriod;

static void exercise(const char* id, int64_t profile) {
    const auto bounds = f21::frameDurations(id, profile);
    assert(bounds.minimum == 329000000 && bounds.maximum == profile);
    const auto maximum = std::chrono::nanoseconds(bounds.maximum);
    assert(maximum + 3s + f21::frameWait(maximum, false) + 500ms < FramePeriod::metadataTimeout);
    assert(bounds.target(true, profile) == bounds.minimum);
    assert(bounds.target(false, 1) == bounds.minimum);
    assert(bounds.target(false, INT64_MAX) == profile);
    assert(bounds.target(false, 500000000) == 500000000);
    const auto unknown = f21::frameDurations(id, 900000000);
    assert(unknown.minimum == unknown.maximum && unknown.nominal == unknown.maximum);

    std::atomic<unsigned> cancel{0};
    constexpr int64_t start = 10000000000LL;
    constexpr int64_t stamp = start + 200000000;
    auto noPace = []() -> int64_t { assert(false); return 0; };
    // Publishing before admission closes the pair. A later request cannot
    // reinterpret a pause as capture time, even inside the request range.
    for (int64_t gap : {int64_t(400000000), profile * 10}) {
        FramePeriod idle(bounds, start, stamp, bounds.minimum);
        assert(idle.result(false) == bounds.nominal);
        assert(idle.begin(cancel, noPace));
        assert(idle.result(false) == bounds.nominal);
        idle.complete(stamp + gap);
        assert(idle.result(true) == bounds.nominal);
    }
    FramePeriod first(bounds, start, stamp, bounds.minimum);
    assert(first.begin(cancel, noPace));
    assert(first.result(false) == 0);
    auto metadata = std::async(std::launch::async, [&] { return first.result(true); });
    assert(metadata.wait_for(10ms) == std::future_status::timeout);
    first.complete(stamp + 367123000);
    assert(metadata.get() == 367123000);
    assert(first.result(false) == 367123000);

    for (int64_t bad : {int64_t(0), stamp, stamp - 1}) {
        FramePeriod isolated(bounds, start, stamp, bounds.minimum);
        assert(isolated.begin(cancel, noPace));
        isolated.complete(bad);
        isolated.complete(stamp + 400000000);
        assert(isolated.result(true) == bounds.nominal);
    }

    // A successful, admitted frame can end on either side of the target.
    for (int64_t elapsed : {bounds.minimum - 1, profile - 1, profile, profile + 1,
                            profile + 50000000}) {
        FramePeriod current(bounds, start, stamp, profile);
        assert(current.begin(cancel, [&] { return start + profile; }));
        current.complete(stamp + elapsed);
        assert(current.result(false) == elapsed);
    }

    FramePeriod manual(bounds, start, stamp, profile);
    int calls = 0;
    assert(manual.begin(cancel, [&] { return start + profile - (calls++ == 0 ? 10000 : 0); }));
    assert(calls == 2);
    manual.complete(stamp + profile);
    assert(manual.result(false) == profile);

    FramePeriod late(bounds, start, stamp, profile);
    assert(late.result(false) == profile);
    calls = 0;
    assert(late.begin(cancel, [&] { return start + profile - (calls++ == 0 ? 10000 : 0); }));
    assert(calls == 2);
    late.complete(stamp + profile + 1);
    assert(late.result(true) == profile);

    FramePeriod paused(bounds, start, stamp, profile);
    std::promise<void> began;
    auto admitted = std::async(std::launch::async, [&] {
        bool firstPoll = true;
        return paused.begin(cancel, [&] {
            if (firstPoll) began.set_value();
            firstPoll = false;
            return stamp;
        });
    });
    began.get_future().wait();
    assert(paused.result(false) == 0);
    auto aborted = std::async(std::launch::async, [&] { return paused.result(true); });
    ++cancel;
    assert(admitted.wait_for(300ms) == std::future_status::ready && !admitted.get());
    paused.complete(0);
    assert(aborted.wait_for(300ms) == std::future_status::ready && aborted.get() == profile);
    FramePeriod cancelled(bounds, start, stamp, bounds.minimum);
    assert(!cancelled.begin(cancel, noPace));
    assert(cancelled.result(false) == bounds.nominal);
}

static void testSlowSuccessor() {
    // Scale the request limit down so waiting past it is cheap. The real
    // capture timeout and flush belong to the request thread.
    constexpr f21::FrameDurations bounds{1000000, 2000000, 3000000};
    constexpr int64_t stamp = 10000000000LL;
    std::atomic<unsigned> cancel{0};
    for (bool failed : {false, true}) {
        FramePeriod period(bounds, stamp - 1, stamp, bounds.maximum);
        assert(period.begin(cancel, [&] { return stamp + bounds.maximum; }));
        assert(period.result(false) == 0);
        std::promise<void> waiting;
        auto result = std::async(std::launch::async, [&] {
            waiting.set_value();
            return period.result(true);
        });
        waiting.get_future().wait();
        assert(result.wait_for(30ms) == std::future_status::timeout);
        period.complete(failed ? 0 : stamp + 40000000);
        assert(result.wait_for(300ms) == std::future_status::ready);
        assert(result.get() == (failed ? bounds.maximum : 40000000));
    }
}

static void testAdmissionRace() {
    const auto bounds = f21::frameDurations("1", 1864000000);
    constexpr int64_t stamp = 10000000000LL;
    std::atomic<unsigned> cancel{0};
    for (unsigned i = 0; i < 200; ++i) {
        FramePeriod period(bounds, stamp - 1, stamp, bounds.minimum);
        std::promise<void> start;
        auto go = start.get_future().share();
        auto result = std::async(std::launch::async, [&] {
            go.wait();
            return period.result(false);
        });
        start.set_value();
        if (i % 2) std::this_thread::yield();
        assert(period.begin(cancel, [] { return int64_t(0); }));
        const auto first = result.get();
        assert(first == 0 || first == bounds.nominal);
        period.complete(stamp + bounds.maximum + 1);
        assert(period.result(true) == (first ? first : bounds.maximum + 1));
    }
}

int main() {
    exercise("0", 1905000000);
    exercise("1", 1864000000);
    testSlowSuccessor();
    testAdmissionRace();
    // Optional host replay. Each row supplies one current and next drain stamp.
    int64_t profile, here, next;
    int manual;
    std::string id;
    std::atomic<unsigned> cancel{0};
    while (std::cin >> id >> profile >> manual >> here >> next) {
        const auto bounds = f21::frameDurations(id, profile);
        const auto target = bounds.target(!manual, bounds.minimum);
        FramePeriod sample(bounds, here - 200000000, here, target);
        assert(sample.begin(cancel, []() -> int64_t { assert(false); return 0; }));
        assert(sample.result(false) == 0);
        sample.complete(next);
        std::cout << bounds.minimum << ' ' << target << ' ' << sample.result(true) << '\n';
    }
}
