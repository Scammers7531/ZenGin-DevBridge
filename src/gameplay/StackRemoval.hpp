#pragma once
// Removes an amount of one item that is spread over several inventory entries.
//
// Each entry is a separate engine call, so a later call can fail after an earlier one succeeded.
// The result always states what was really removed; the caller must not hide a partial change.
// No engine dependencies.

#include <algorithm>
#include <string>

namespace devbridge::gameplay {

struct StackRemoval {
    int before = -1;      // counted by the engine; -1: could not be counted
    int after = -1;
    int requested = 0;
    std::string reason;   // empty after a complete removal
    bool complete() const { return reason.empty(); }
    // Nothing changed for certain. Otherwise only a restored baseline gives a known inventory.
    bool untouched() const { return before >= 0 && after == before; }
    int removed() const { return before >= 0 && after >= 0 ? before - after : -1; }
};

// count() returns the total amount or -1. next() selects an entry that may be removed and returns
// its amount, or 0. remove(n) takes n units from the entry that next() selected last.
template <class Count, class Next, class Remove>
StackRemoval removeStacks(int amount, Count count, Next next, Remove remove) {
    StackRemoval result;
    result.requested = amount;
    result.before = result.after = count();
    if (result.before < 0) { result.reason = "inventory_not_countable"; return result; }
    int remaining = amount;
    while (remaining > 0) {
        const int available = next();
        if (available <= 0) { result.reason = "no_removable_entry"; return result; }
        const int take = std::min(remaining, available), expected = result.after - take;
        remove(take);
        result.after = count();
        if (result.after < 0) { result.reason = "inventory_not_countable"; return result; }
        if (result.after != expected) { result.reason = "unexpected_amount"; return result; }
        remaining -= take;
    }
    return result;
}

}  // namespace devbridge::gameplay
