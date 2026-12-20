#include "script/ScriptTrace.hpp"

#include <algorithm>

namespace devbridge::script {

void ScriptTrace::reset() {
    const std::set<int> keep = tracepoints_;
    const std::set<int> keepFilter = filter_;
    const bool keepRecent = recordRecent_;
    *this = ScriptTrace(limits_);
    tracepoints_ = keep;
    filter_ = keepFilter;
    recordRecent_ = keepRecent;
}

bool ScriptTrace::setTracepoints(const std::set<int>& positions) {
    if (positions.size() > limits_.maxTracepoints) return false;
    tracepoints_ = positions;
    return true;
}

bool ScriptTrace::enter(int position, std::uint64_t nowMs, std::uint64_t nowUs) {
    ++totalCalls_;
    bool counted = false;
    auto it = functions_.find(position);
    const bool selected = filter_.empty() || filter_.count(position) != 0;
    if (selected && it == functions_.end()) {
        if (functions_.size() >= limits_.maxFunctions) {
            ++droppedFunctions_;
        } else {
            it = functions_.emplace(position, FunctionStats{}).first;
            it->second.firstSeenMs = nowMs;
        }
    }
    if (selected && it != functions_.end()) {
        counted = true;
        ++it->second.calls;
        it->second.lastSeenMs = nowMs;
    }
    const int newDepth = static_cast<int>(depth()) + 1;
    maxDepthSeen_ = std::max(maxDepthSeen_, newDepth);
    if (counted) it->second.maxDepth = std::max(it->second.maxDepth, newDepth);
    if (frames_.size() < limits_.maxStackDepth) {
        frames_.push_back({position, nowUs, nowMs, counted});
    } else {
        // Beyond the limit only count (memory stays bounded); exit() balances through overflow_.
        ++overflow_;
    }
    if (tracepoints_.count(position) != 0) {
        if (hits_.size() >= limits_.maxHits) {
            ++droppedHits_;
        } else {
            TraceHit hit;
            hit.position = position;
            hit.atMs = nowMs;
            hit.stack = currentStack();
            hits_.push_back(std::move(hit));
        }
    }
    return counted;
}

void ScriptTrace::exit(int position, std::uint64_t nowUs) {
    // Calls deeper than maxStackDepth are not stored; the innermost exits belong to them.
    if (overflow_ > 0) {
        --overflow_;
        return;
    }
    // Wyjątek lub przerwanie interpretera mogą zostawić ramki; szukamy odpowiadającej od góry.
    std::size_t index = frames_.size();
    while (index > 0 && frames_[index - 1].position != position) --index;
    if (index == 0) {
        ++unbalancedExits_;
        return;
    }
    unbalancedExits_ += frames_.size() - index;  // pominięte ramki były niezamknięte
    const Frame frame = frames_[index - 1];
    frames_.resize(index - 1);
    const std::uint64_t duration = nowUs >= frame.startUs ? nowUs - frame.startUs : 0;
    if (frame.counted) {
        FunctionStats& stats = functions_[position];
        stats.inclusiveUs += duration;
        stats.maxUs = std::max(stats.maxUs, duration);
    }
    if (recordRecent_ && frame.counted) {
        if (recent_.size() >= limits_.maxRecent) recent_.pop_front();
        recent_.push_back({position, static_cast<int>(frames_.size()) + 1, frame.atMs, duration});
    }
}

std::vector<int> ScriptTrace::currentStack() const {
    std::vector<int> stack;
    stack.reserve(frames_.size());
    for (const Frame& frame : frames_) stack.push_back(frame.position);
    return stack;
}

std::vector<std::pair<int, FunctionStats>> ScriptTrace::top(std::size_t count, SortBy by) const {
    std::vector<std::pair<int, FunctionStats>> rows(functions_.begin(), functions_.end());
    const auto key = [by](const FunctionStats& s) {
        return by == SortBy::Calls ? s.calls : by == SortBy::InclusiveTime ? s.inclusiveUs : s.maxUs;
    };
    std::stable_sort(rows.begin(), rows.end(), [&](const auto& a, const auto& b) { return key(a.second) > key(b.second); });
    if (rows.size() > count) rows.resize(count);
    return rows;
}

}  // namespace devbridge::script
