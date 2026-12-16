// SPDX-License-Identifier: Apache-2.0
#include "../F21FrameLight.h"

#include <cassert>
#include <type_traits>

using State = f21::TorchState;

struct Session {
    State first, last;
    unsigned starts = 0, stops = 0;
    bool requested = false, retained = false;

    State begin(bool illuminate) {
        ++starts;
        requested = illuminate;
        return first;
    }

    // Report the observation before shutdown, or Fault if shutdown failed.
    State finish(bool keep) {
        ++stops;
        retained = keep;
        return last;
    }
};

using Frame = f21::FrameLight<Session>;
using Result = Frame::Result;
static_assert(!std::is_copy_constructible_v<Frame>);
static_assert(!std::is_move_constructible_v<Frame>);

static void capture(State first, State last, bool illuminate, bool continuous, Result expected) {
    Session session{first, last};
    {
        Frame frame(&session, illuminate, continuous);
        assert(frame.finish() == Result::Error);
        assert(session.stops == 0);
        assert(frame.begin());
        assert(!frame.begin());
        assert(session.starts == 1 && session.requested == illuminate);
        assert(frame.finish() == expected);
        assert(session.stops == 1);
        assert(session.retained == (continuous && first == State::On));
        assert(frame.finish() == Result::Error);
        assert(!frame.begin());
    }
    assert(session.stops == 1);
}

static void cancel(State first, bool request, bool admitted) {
    Session session{first, State::Off};
    {
        Frame frame(&session, request, true);
        assert(frame.begin() == admitted);
        // A rejected request, failed queue or failed dequeue returns early.
    }
    assert(session.starts == 1 && session.stops == 1 && !session.retained);
}

int main() {
    Frame front(nullptr, false, false);
    assert(front.begin() && front.finish() == Result::Unavailable);
    Frame unsupported(nullptr, true, false);
    assert(!unsupported.begin());

    Session previous{State::On, State::On};
    { Frame cancelled(&previous, true, true); }
    assert(previous.starts == 0 && previous.stops == 1 && !previous.retained);
    cancel(State::On, true, true);
    cancel(State::On, false, false);
    cancel(State::Fault, true, false);
    cancel(State::Fault, false, false);

    capture(State::Off, State::Off, false, false, Result::Ready);
    capture(State::Off, State::On, false, false, Result::Error);
    capture(State::Cooling, State::Off, true, true, Result::Charging);
    capture(State::Off, State::Cooling, false, false, Result::Charging);
    capture(State::Cooling, State::Cooling, true, false, Result::Charging);
    capture(State::On, State::On, true, false, Result::Fired);
    capture(State::On, State::On, true, true, Result::Fired);
    capture(State::On, State::Off, true, false, Result::Partial);
    capture(State::On, State::Cooling, true, true, Result::Partial);
    capture(State::On, State::Fault, true, false, Result::Error);
    capture(State::Off, State::Fault, false, false, Result::Error);
}
