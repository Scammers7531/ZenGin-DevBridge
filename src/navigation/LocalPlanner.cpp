#include "navigation/LocalPlanner.hpp"
#include <algorithm>
#include <cmath>
#include <limits>

namespace devbridge::navigation {
namespace {
double horizontal(const Vec3& a, const Vec3& b) {
    return std::hypot(static_cast<double>(a.x) - b.x, static_cast<double>(a.z) - b.z);
}
}

LocalPlanner::LocalPlanner(Vec3 start, Vec3 goal, double arrival) : start_(start), goal_(goal), arrival_(arrival) {
    Cell& center = cells_[radius * width + radius];
    center.position = start;
    center.open = true;
    frontier_.push({horizontal(start, goal), 0, radius * width + radius});
}

LocalPlanner::Status LocalPlanner::step(const Probe& probe, int maxChecks) {
    if (status_ != Status::Searching) return status_;
    static constexpr int dx[] = {1, 0, -1, 0, 1, -1, -1, 1};
    static constexpr int dz[] = {0, 1, 0, -1, 1, 1, -1, -1};
    for (int checks = 0; checks < std::max(1, maxChecks);) {
        if (current_ < 0) {
            while (!frontier_.empty()) {
                const Entry entry = frontier_.top();
                frontier_.pop();
                const Cell& cell = cells_[entry.index];
                if (!cell.open || cell.closed || entry.cost != cell.cost) continue;
                current_ = entry.index;
                break;
            }
            if (current_ < 0 || expanded_ >= 320) return status_ = Status::Exhausted;
            Cell& cell = cells_[current_];
            cell.closed = true; cell.open = false;
            ++expanded_; direction_ = 0;
            if (current_ != radius * width + radius && horizontal(cell.position, goal_) <= 135.0) {
                Vec3 end, target = goal_;
                if (arrival_ > 0.0) {
                    // Stop beside an occupied goal, on the side of this cell.
                    // The grid alone need not contain a point that close.
                    const double away = horizontal(cell.position, goal_);
                    const double part = away > 1.0 ? std::max(0.0, arrival_ - 6.0) / away : 1.0;
                    target.x += static_cast<float>((cell.position.x - goal_.x) * part);
                    target.z += static_cast<float>((cell.position.z - goal_.z) * part);
                }
                ++checks;
                if (probe(cell.position, target, end) &&
                    (arrival_ > 0.0 ? distance(end, goal_) <= arrival_ : std::abs(end.y - goal_.y) <= 90.0f)) {
                    for (int i = current_; i >= 0; i = cells_[i].parent)
                        path_.push_back(cells_[i].position);
                    std::reverse(path_.begin(), path_.end());
                    if (!path_.empty()) path_.erase(path_.begin());
                    path_.push_back(end);
                    return status_ = Status::Found;
                }
                if (checks >= std::max(1, maxChecks)) return status_;
            }
        }
        const int x = current_ % width, z = current_ / width;
        const int nx = x + dx[direction_], nz = z + dz[direction_];
        ++direction_;
        const int parent = current_;
        if (direction_ == 8) current_ = -1;
        if (nx < 0 || nz < 0 || nx >= width || nz >= width) continue;
        const int next = nz * width + nx;
        if (cells_[next].closed) continue;
        Vec3 candidate{start_.x + (nx - radius) * 90.0f, cells_[parent].position.y,
                       start_.z + (nz - radius) * 90.0f};
        // The horizontal endpoint is fixed. Avoid expensive engine probes when
        // even the shortest possible edge cannot improve the existing route.
        const double lowerCost = cells_[parent].cost + horizontal(cells_[parent].position, candidate);
        if (cells_[next].open && lowerCost >= cells_[next].cost - 0.00001) continue;
        Vec3 grounded;
        ++checks;
        if (!probe(cells_[parent].position, candidate, grounded)) continue;
        const double cost = cells_[parent].cost + horizontal(cells_[parent].position, grounded);
        Cell& cell = cells_[next];
        if (!cell.open || cost < cell.cost) {
            cell.position = grounded; cell.cost = cost; cell.parent = parent; cell.open = true;
            frontier_.push({cost + horizontal(grounded, goal_), cost, next});
        }
    }
    return status_;
}

} // namespace devbridge::navigation
