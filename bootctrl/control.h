// SPDX-License-Identifier: Apache-2.0
#pragma once

#include <array>
#include <cstdint>
#include <optional>

namespace f21 {

using Control = std::array<uint8_t, 32>;
using Snapshot = std::array<uint8_t, 64>;
enum class Merge : int32_t { None, Unknown, Snapshotted, Merging, Cancelled };

struct State {
    Control control;
    Snapshot snapshot;
    uint8_t config;  // EXT_CSD PARTITION_CONFIG

    bool operator==(const State& other) const;
    bool valid() const;
    bool bootable(int slot) const;
    bool successful(int slot) const;
    int preferred() const;
    int regionSlot() const;
    std::optional<int> active() const;
    Merge mergeStatus(int current) const;
};

bool validSlot(int slot);

// The caller serializes operations. Storage must reject stale preimages and
// perform durable writes. A failed write may have reached the device.
struct Storage {
    virtual ~Storage() = default;
    virtual bool read(State* out) = 0;
    virtual bool writeControl(const Control& before, const Control& after) = 0;
    virtual bool selectRegion(uint8_t before, uint8_t after) = 0;
    virtual bool writeSnapshot(const Snapshot& before, const Snapshot& after) = 0;
};

class BootControl final {
  public:
    BootControl(Storage& storage, int current) : storage_(storage), current_(current) {}
    std::optional<State> inspect() const;
    bool markSuccessful();
    bool setActive(int slot);
    bool setUnbootable(int slot);
    bool setMergeStatus(Merge status);

  private:
    bool commit(const State& before, State after);
    Storage& storage_;
    const int current_;
};

}  // namespace f21
