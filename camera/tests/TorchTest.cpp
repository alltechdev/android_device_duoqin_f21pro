// SPDX-License-Identifier: Apache-2.0
#include "../F21Torch.h"
#include <atomic>
#include <cassert>
#include <iostream>
#include <vector>

using namespace f21;
using namespace std::chrono_literals;

struct Fixture {
    std::atomic<TorchState> state{TorchState::Off};
    std::atomic<int> enables{0}, disables{0};
    std::atomic<bool> badRead{false}, partial{false}, stuck{false}, refused{false};
    TorchState readState() { return badRead ? TorchState::Fault : state.load(); }
    bool writeLevel(bool on) {
        if (on) {
            ++enables;
            if (!refused) state = TorchState::On;
            return !partial;
        }
        ++disables;
        if (!stuck && state == TorchState::On) state = TorchState::Cooling;
        return !stuck;
    }
};

static void waitFor(F21Torch<Fixture>& torch, TorchState expected) {
    for (int i = 0; i < 200 && torch.current() != expected; ++i)
        std::this_thread::sleep_for(5ms);
    assert(torch.current() == expected);
}

static void provider() {
    Fixture f;
    F21Torch<Fixture> t(f, 100ms);
    TorchStatus status;
    auto expect = [&](TorchStatus expected) {
        assert(t.nextStatus(status) && status == expected);
    };
    expect(TorchStatus::AvailableOff);
    // Simulate a stalled framework callback with repeated open failures.
    for (int i = 0; i < 100; ++i) {
        F21Torch<Fixture>::Session temp;
        assert(t.reserve(temp) == TorchResult::Ok);
    }
    assert(t.set("0", true) == TorchResult::Busy);
    assert(t.set("0", false) == TorchResult::Ok);
    for (int i = 0; i < 16; ++i) {
        expect(TorchStatus::Unavailable);
        expect(TorchStatus::AvailableOff);
    }
    assert(t.set("0", true) == TorchResult::Ok);
    expect(TorchStatus::AvailableOn);
    {
        F21Torch<Fixture>::Session first, second;
        assert(t.reserve(first) == TorchResult::Ok);
        assert(f.state == TorchState::Cooling);
        expect(TorchStatus::Unavailable);
        assert(t.reserve(second) == TorchResult::Busy);
        second.reset();
        f.state = TorchState::Off;
        waitFor(t, TorchState::Off);
        assert(t.set("0", true) == TorchResult::Busy);
        assert(t.set("0", false) == TorchResult::Busy);
    }
    expect(TorchStatus::AvailableOff);
    assert(t.set("0", true) == TorchResult::Ok);
    // A delayed dispatcher sees both the enable and autonomous expiry.
    waitFor(t, TorchState::Cooling);
    expect(TorchStatus::AvailableOn);
    expect(TorchStatus::Unavailable);
    f.state = TorchState::Off;
    expect(TorchStatus::AvailableOff);
    F21Torch<Fixture>::Session session;
    f.stuck = true;
    f.state = TorchState::On;
    assert(t.reserve(session) == TorchResult::Error);
    expect(TorchStatus::Unavailable);
    f.stuck = false;
    assert(t.reserve(session) == TorchResult::Ok);
    session.reset();
    session.reset();
    std::thread waiter([&] { assert(!t.nextStatus(status)); });
    assert(t.disconnect() == TorchResult::Ok);
    waiter.join();
    assert(t.reserve(session) == TorchResult::Error);
}

static void acknowledgments() {
    Fixture f;
    F21Torch<Fixture> t(f);
    TorchStatus status;
    uint64_t epoch;
    t.resync();
    assert(t.nextStatus(status, epoch) && status == TorchStatus::AvailableOff);
    assert(t.generation() == epoch);
    assert(t.set("0", true) == TorchResult::Ok);
    t.resync();
    assert(t.generation() != epoch);
    assert(t.nextStatus(status, epoch) && status == TorchStatus::AvailableOn);
    assert(t.generation() == epoch);
    assert(t.set("0", true) == TorchResult::Ok);
    assert(t.nextStatus(status) && status == TorchStatus::AvailableOn);
    assert(f.enables == 1);
    assert(t.set("0", false) == TorchResult::Ok);
    assert(t.nextStatus(status) && status == TorchStatus::AvailableOff);
    assert(t.nextStatus(status) && status == TorchStatus::Unavailable);
    t.resync();
    assert(t.nextStatus(status) && status == TorchStatus::Unavailable);
}

static void capture() {
    using State = TorchState;
    using Session = F21Torch<Fixture>::Session;
    {
        Fixture f;
        F21Torch<Fixture> t(f);
        Session s;
        assert(s.begin(true) == State::Fault && s.finish(false) == State::Fault);
        assert(t.reserve(s) == TorchResult::Ok);
        assert(s.begin(false) == State::Off && s.finish(true) == State::Off);
        assert(f.enables == 0);
        assert(s.begin(true) == State::On && s.finish(false) == State::On);
        assert(f.state == State::Cooling && t.current() == State::Cooling);
        assert(s.begin(true) == State::Cooling && s.finish(true) == State::Cooling);
        assert(f.enables == 1);
        f.state = State::Off;
        assert(s.begin(true) == State::On && s.finish(true) == State::On);
        assert(s.begin(false) == State::Cooling && s.finish(false) == State::Cooling);
        assert(f.state == State::Cooling);
        f.state = State::Off;
        assert(s.begin(true) == State::On);
        f.state = State::Cooling;  // independent hardware timeout
        assert(s.finish(true) == State::Cooling && f.enables == 3);
        f.state = State::Off;
        assert(s.begin(true) == State::On);
        s.reset();
        assert(f.state == State::Cooling && s.begin(true) == State::Fault);
    }
    {
        Fixture f;
        F21Torch<Fixture> t(f, 120ms);
        Session s;
        assert(t.reserve(s) == TorchResult::Ok);
        assert(s.begin(true) == State::On);
        for (int i = 0; i < 40; ++i) {
            std::this_thread::sleep_for(5ms);
            if (s.finish(true) != State::On || s.begin(true) != State::On) break;
        }
        assert(f.state == State::Cooling && f.enables == 1);
        assert(s.finish(true) == State::Cooling);
    }
    {
        Fixture f;
        F21Torch<Fixture> t(f);
        Session s;
        assert(t.reserve(s) == TorchResult::Ok);
        f.partial = true;
        assert(s.begin(true) == State::Fault && f.state == State::Cooling);
        f.partial = false;
        f.state = State::Off;
        assert(s.begin(true) == State::On);
        f.badRead = true;
        assert(s.finish(true) == State::Fault && f.state == State::Cooling);
        f.badRead = false;
        assert(s.begin(false) == State::Cooling);
        f.state = State::Off;
        assert(s.begin(true) == State::On);
        f.stuck = true;
        assert(s.finish(false) == State::Fault && t.current() == State::Fault);
        f.stuck = false;
        s.reset();
        assert(f.state == State::Cooling);
    }
    {
        Fixture f;
        F21Torch<Fixture> t(f);
        Session s;
        assert(t.reserve(s) == TorchResult::Ok);
        assert(s.begin(true) == State::On);
        std::vector<std::thread> calls;
        for (int i = 0; i < 16; ++i)
            calls.emplace_back([&] { s.begin(true); s.finish(true); });
        s.reset();
        for (auto& th : calls) th.join();
        assert(f.enables == 1 && f.state == State::Cooling);
        f.state = State::Off;
        assert(t.reserve(s) == TorchResult::Ok);
        assert(s.begin(true) == State::On);
        assert(t.disconnect() == TorchResult::Ok);
        assert(s.finish(true) == State::Fault && s.begin(true) == State::Fault);
        assert(f.state == State::Cooling);
    }
}

static void delayedRejection() {
    for (bool takeover : {false, true}) {
        Fixture f;
        F21Torch<Fixture> t(f);
        t.resync();
        auto receive = [&](TorchStatus expected) {
            TorchEvent event;
            assert(t.nextStatus(event) && event.status == expected);
            return event;
        };
        receive(TorchStatus::AvailableOff);
        assert(t.set("0", true) == TorchResult::Ok);
        const auto first = receive(TorchStatus::AvailableOn);
        // The original listener is blocked. Its duplicate acknowledgment
        // stays queued until after the second activation.
        assert(t.set("0", true) == TorchResult::Ok);
        if (takeover) {
            F21Torch<Fixture>::Session session;
            assert(t.reserve(session) == TorchResult::Ok);
        } else {
            f.state = TorchState::Cooling;  // kernel cutoff
            assert(t.set("0", true) == TorchResult::Busy);
        }
        assert(t.current() == TorchState::Cooling);
        f.state = TorchState::Off;
        assert(t.set("0", true) == TorchResult::Ok);
        const int stops = f.disables;
        t.rejectOn(first);
        const auto duplicate = receive(TorchStatus::AvailableOn);
        assert(duplicate.activation == first.activation);
        t.rejectOn(duplicate);
        t.rejectOn(receive(TorchStatus::Unavailable));
        TorchEvent current;
        assert(t.nextStatus(current));
        // The monitor can observe cooldown recovery before the next enable.
        if (current.status == TorchStatus::AvailableOff)
            current = receive(TorchStatus::AvailableOn);
        assert(current.status == TorchStatus::AvailableOn);
        assert(current.generation == first.generation && current.activation != first.activation);
        assert(f.disables == stops && f.state == TorchState::On);
        t.resync();
        t.rejectOn(current);
        assert(f.disables == stops && f.state == TorchState::On);
        const auto rebound = receive(TorchStatus::AvailableOn);
        assert(rebound.generation != current.generation && rebound.activation == current.activation);
        t.rejectOn(rebound);
        t.rejectOn(rebound);
        assert(f.disables == stops + 1 && f.state == TorchState::Cooling);
        receive(TorchStatus::Unavailable);
    }
    Fixture f;
    F21Torch<Fixture> t(f);
    t.resync();
    TorchEvent event;
    assert(t.nextStatus(event));
    assert(t.set("0", true) == TorchResult::Ok);
    assert(t.nextStatus(event) && event.status == TorchStatus::AvailableOn);
    assert(t.disconnect() == TorchResult::Ok);
    const int stops = f.disables;
    t.rejectOn(event);
    assert(f.state == TorchState::Cooling && f.disables == stops && !t.nextStatus(event));
}

int main() {
    delayedRejection();
    capture();
    acknowledgments();
    provider();
    {
        Fixture f;
        F21Torch<Fixture> t(f, 120ms);
        assert(t.set("1", true) == TorchResult::Unsupported);
        assert(t.set("00", true) == TorchResult::Unsupported);
        assert(f.enables == 0);
        assert(t.set("0", true) == TorchResult::Ok);
        assert(t.current() == TorchState::On);
        for (int i = 0; i < 40; ++i) {
            std::this_thread::sleep_for(5ms);
            if (t.set("0", true) == TorchResult::Busy) break;
        }
        assert(t.current() == TorchState::Cooling && f.enables == 1);
        assert(t.set("0", true) == TorchResult::Busy);
        f.state = TorchState::Off;
        waitFor(t, TorchState::Off);
    }
    {
        Fixture f;
        f.badRead = true;
        F21Torch<Fixture> t(f);
        assert(t.set("0", true) == TorchResult::Error && f.enables == 0);
        f.badRead = false;
        assert(t.set("0", false) == TorchResult::Ok);
        f.refused = true;
        assert(t.set("0", true) == TorchResult::Error && f.state == TorchState::Off);
        f.refused = false;
        f.partial = true;
        assert(t.set("0", true) == TorchResult::Error && f.state == TorchState::Cooling);
    }
    {
        Fixture f;
        f.state = TorchState::On;
        F21Torch<Fixture> t(f);
        assert(f.state == TorchState::Cooling);
        f.state = TorchState::Off;
        assert(t.set("0", true) == TorchResult::Ok);
        f.badRead = true;
        waitFor(t, TorchState::Fault);
        assert(f.state == TorchState::Cooling && t.set("0", true) == TorchResult::Error);
    }
    {
        Fixture f;
        F21Torch<Fixture> t(f);
        std::vector<std::thread> threads;
        for (int i = 0; i < 32; ++i)
            threads.emplace_back([&] { assert(t.set("0", true) == TorchResult::Ok); });
        for (auto& th : threads) th.join();
        assert(f.enables == 1);
        threads.clear();
        for (int i = 0; i < 32; ++i)
            threads.emplace_back([&] { t.set("0", true); });
        assert(t.disconnect() == TorchResult::Ok);
        for (auto& th : threads) th.join();
        assert(f.enables == 1 && f.state == TorchState::Cooling);
        assert(t.set("0", true) == TorchResult::Error);
    }
    {
        Fixture f;
        {
            F21Torch<Fixture> t(f);
            assert(t.set("0", true) == TorchResult::Ok);
            f.stuck = true;
            assert(t.set("0", false) == TorchResult::Error);
            assert(t.current() == TorchState::Fault);
            assert(t.set("0", true) == TorchResult::Error);
            f.stuck = false;
        }
        assert(f.state == TorchState::Cooling);
    }
    std::cout << "PASS delayed callback rejection, capture transitions, provider sessions, ordered status events, rear-only, deadline, cooldown, partial writes, read errors, stuck OFF, concurrency and disconnect\n";
}
