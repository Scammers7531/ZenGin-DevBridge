#pragma once

#include "navigation/RoutePlanner.hpp"
#include <array>
#include <functional>
#include <queue>

namespace devbridge::navigation {

// A bounded, incremental 2.5D search. The adapter verifies each traversable
// edge and supplies the grounded endpoint. No engine calls occur here.
class LocalPlanner {
public:
    using Probe = std::function<bool(const Vec3&, const Vec3&, Vec3&)>;
    enum class Status { Searching, Found, Exhausted };
    // A positive arrival distance accepts any verified cell that close to the
    // goal, for goals which are themselves occupied by an object.
    LocalPlanner(Vec3 start, Vec3 goal, double arrival = 0.0);
    Status step(const Probe& probe, int maxChecks = 2);
    const std::vector<Vec3>& path() const { return path_; }
    int expanded() const { return expanded_; }

private:
    static constexpr int radius = 14, width = radius * 2 + 1, count = width * width;
    struct Cell {
        Vec3 position{};
        double cost = 0;
        int parent = -1;
        bool open = false, closed = false;
    };
    std::array<Cell, count> cells_{};
    struct Entry {
        double score, cost;
        int index;
        bool operator<(const Entry& other) const {
            return score != other.score ? score > other.score : index > other.index;
        }
    };
    std::priority_queue<Entry> frontier_;
    Vec3 start_, goal_;
    double arrival_ = 0.0;
    std::vector<Vec3> path_;
    int current_ = -1, direction_ = 0, expanded_ = 0;
    Status status_ = Status::Searching;
};

} // namespace devbridge::navigation
