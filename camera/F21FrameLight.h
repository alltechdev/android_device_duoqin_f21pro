// SPDX-License-Identifier: Apache-2.0
#pragma once

#include "F21Torch.h"

namespace f21 {

// The receiver consumes exactly one new frame per QBUF. Never illuminate
// a stale buffer reclaimed after flush, or let a failed capture retain light.
template <class Session>
class FrameLight {
    Session* session;
    bool requested;
    bool continuous;
    bool started = false;
    bool complete = false;
    TorchState initial = TorchState::Off;

  public:
    enum class Result { Unavailable, Ready, Charging, Partial, Fired, Error };

    FrameLight(Session* owner, bool illuminate, bool keep)
        : session(owner), requested(illuminate), continuous(keep) {}
    FrameLight(const FrameLight&) = delete;
    FrameLight& operator=(const FrameLight&) = delete;
    ~FrameLight() {
        if (session && !complete) session->finish(false);
    }

    bool isContinuous() const { return continuous; }

    bool begin() {
        if (started || complete) return false;
        started = true;
        if (!session) return !requested;
        initial = session->begin(requested);
        return initial != TorchState::Fault && (requested || initial != TorchState::On);
    }

    Result finish() {
        if (!started || complete) return Result::Error;
        complete = true;
        if (!session) return Result::Unavailable;
        const bool lit = initial == TorchState::On;
        const auto final = session->finish(lit && continuous);
        if (initial == TorchState::Fault || final == TorchState::Fault ||
            (!lit && final == TorchState::On)) return Result::Error;
        if (lit) return final == TorchState::On ? Result::Fired : Result::Partial;
        if (initial == TorchState::Cooling || final == TorchState::Cooling)
            return Result::Charging;
        return Result::Ready;
    }
};

using CaptureLight = FrameLight<F21Torch<>::Session>;
}  // namespace f21
