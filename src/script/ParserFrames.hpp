// Matches interpreter calls with their returns by the address of the machine stack frame.
//
// Portable logic without engine headers. The stack grows down, so a nested call has a lower
// address. A call that was abandoned (for example by an exception) never reports its return;
// its record is dropped as soon as a call or a return at the same or a higher address is seen.

#pragma once

#include <cstddef>
#include <cstdint>
#include <vector>

namespace devbridge::script {

class ParserFrames {
public:
    void clear() { frames_.clear(); }
    std::size_t depth() const { return frames_.size(); }

    void enter(std::uintptr_t address, int position) {
        while (!frames_.empty() && frames_.back().address <= address) frames_.pop_back();
        frames_.push_back({address, position});
    }

    // False for a call that began before the trace or belongs to another parser.
    bool leave(std::uintptr_t address, int& position) {
        while (!frames_.empty() && frames_.back().address < address) frames_.pop_back();
        if (frames_.empty() || frames_.back().address != address) return false;
        position = frames_.back().position;
        frames_.pop_back();
        return true;
    }

private:
    struct Frame { std::uintptr_t address; int position; };
    std::vector<Frame> frames_;
};

}  // namespace devbridge::script