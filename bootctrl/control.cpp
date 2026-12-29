// SPDX-License-Identifier: Apache-2.0
#include "control.h"

#include <cstring>
#include <zlib.h>

namespace f21 {
namespace {

constexpr int kCrc = 28;
constexpr uint8_t kPriority = 0x0f;
constexpr uint8_t kAttempts = 0x70;
constexpr uint8_t kSuccessful = 0x80;
constexpr uint8_t kBootRegion = 0x38;
constexpr int offset(int slot) { return 12 + 2 * slot; }

uint32_t checksum(const Control& bytes) {
    return static_cast<uint32_t>(crc32(0, bytes.data(), kCrc));
}

uint32_t le32(const uint8_t* p) {
    return uint32_t(p[0]) | (uint32_t(p[1]) << 8) | (uint32_t(p[2]) << 16) |
           (uint32_t(p[3]) << 24);
}

void setRegion(State* state, int slot) {
    state->config = (state->config & ~kBootRegion) | ((slot + 1) << 3);
}

// Both boot stages compare priorities before checking retries. Ties go to A.
void prefer(State* state, int slot) {
    auto& other = state->control[offset(1 - slot)];
    if ((other & kPriority) == kPriority) --other;
    state->control[offset(slot)] |= kPriority;
    setRegion(state, slot);
}

}  // namespace

bool validSlot(int slot) {
    return slot == 0 || slot == 1;
}

bool State::operator==(const State& other) const {
    return control == other.control && snapshot == other.snapshot && config == other.config;
}

bool State::valid() const {
    // The F21 has two OEM padding patterns. Neither the unused fields nor
    // the suffix bytes are a reliable indicator of the running slot.
    return !std::memcmp(&control[4], "BCAB", 4) && control[8] == 1 && (control[9] & 7) == 2 &&
           le32(&control[kCrc]) == checksum(control) && snapshot[0] == 2 &&
           le32(&snapshot[1]) == 0x56740ab0 && snapshot[5] <= uint8_t(Merge::Cancelled) &&
           validSlot(snapshot[6]) && !(config & 0x87) && validSlot(regionSlot());
}

bool State::bootable(int slot) const {
    return validSlot(slot) && (control[offset(slot)] & kAttempts);
}

bool State::successful(int slot) const {
    return bootable(slot) && (control[offset(slot)] & kSuccessful);
}

int State::preferred() const {
    return (control[offset(1)] & kPriority) > (control[offset(0)] & kPriority) ? 1 : 0;
}

int State::regionSlot() const {
    return ((config & kBootRegion) >> 3) - 1;
}

std::optional<int> State::active() const {
    int slot = preferred();
    if (!valid() || slot != regionSlot() || !bootable(slot) ||
        !(control[offset(slot)] & kPriority)) return std::nullopt;
    return slot;
}

Merge State::mergeStatus(int current) const {
    auto status = static_cast<Merge>(snapshot[5]);
    if (status == Merge::Snapshotted && current == snapshot[6]) return Merge::None;
    return status;
}

std::optional<State> BootControl::inspect() const {
    State first{}, second{};
    if (!validSlot(current_) || !storage_.read(&first) || !first.valid() ||
        !storage_.read(&second) || !(first == second)) return std::nullopt;
    return first;
}

bool BootControl::commit(const State& before, State after) {
    uint32_t crc = checksum(after.control);
    for (int n = 0; n < 4; ++n) after.control[kCrc + n] = (crc >> (8 * n)) & 0xff;
    if (!after.active() || !(inspect() == before)) return false;
    if (before.control != after.control && !storage_.writeControl(before.control, after.control))
        return false;

    // The MediaTek preloader uses priority to repair a mismatched region.
    // Write durable metadata first. If the switch failed with a confirmed
    // unchanged card, restore the previous coherent record. Never write over
    // a torn record or guess the result of an unobservable card command.
    if (after.config != before.config) {
        State intermediate = after;
        intermediate.config = before.config;
        if (!(inspect() == intermediate)) return false;
        const bool ok = storage_.selectRegion(before.config, after.config);
        const auto observed = inspect();
        if (observed == after) return ok;
        if (observed == intermediate && before.active() && before.control != after.control) {
            if (storage_.writeControl(after.control, before.control)) {
                (void)inspect();
            }
        }
        return false;
    }
    return inspect() == after;
}

bool BootControl::markSuccessful() {
    auto state = inspect();
    if (!state || state->preferred() != current_ || state->regionSlot() != current_) return false;
    State next = *state;
    // The preloader can consume the last attempt immediately before entry.
    auto& slot = next.control[offset(current_)];
    slot = (slot & kPriority) | kSuccessful | 0x10;
    if (next.control[20] == 1) next.control[20] = 0;
    return commit(*state, next);
}

bool BootControl::setActive(int slot) {
    if (!validSlot(slot)) return false;
    auto state = inspect();
    if (!state || state->mergeStatus(current_) == Merge::Merging) return false;
    if (slot != current_ && !state->successful(current_)) return false;
    State next = *state;
    prefer(&next, slot);
    // Preserve a working mark on cancellation. The updater must make the
    // target unbootable before replacing it. MTK grants six fresh attempts.
    next.control[offset(slot)] = (next.control[offset(slot)] & kSuccessful) | 0x6f;
    if (slot != current_) next.control[offset(slot) + 1] &= 0xfe;
    return commit(*state, next);
}

bool BootControl::setUnbootable(int slot) {
    if (!validSlot(slot)) return false;
    auto state = inspect();
    if (!state || state->mergeStatus(current_) == Merge::Merging ||
        !state->successful(1 - slot)) return false;
    State next = *state;
    next.control[offset(slot)] &= kPriority;
    // Invalidating a pending winner must also restore the working bank.
    if (state->preferred() == slot || state->regionSlot() == slot) prefer(&next, 1 - slot);
    return commit(*state, next);
}

bool BootControl::setMergeStatus(Merge status) {
    if (status < Merge::None || status > Merge::Cancelled) return false;
    auto state = inspect();
    if (!state) return false;
    State next = *state;
    next.snapshot[5] = static_cast<uint8_t>(status);
    next.snapshot[6] = static_cast<uint8_t>(current_);
    if (state->snapshot != next.snapshot &&
        !storage_.writeSnapshot(state->snapshot, next.snapshot)) return false;
    return inspect() == next;
}

}  // namespace f21
