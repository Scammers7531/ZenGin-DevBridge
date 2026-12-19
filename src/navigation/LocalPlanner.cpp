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

LocalPlanner::LocalPlanner(Vec3 start, Vec3 goal) : start_(start), goal_(goal) {
    Cell& center = cells_[radius * width + radius];
    center.position = start;
    center.open = true;
}

LocalPlanner::Status LocalPlanner::step(const Probe& probe, int maxChecks) {
    if (status_ != Status::Searching) return status_;
    static constexpr int dx[] = {1, 0, -1, 0, 1, -1, -1, 1};
    static constexpr int dz[] = {0, 1, 0, -1, 1, 1, -1, -1};
    for (int checks = 0; checks < std::max(1, maxChecks);) {
        if (current_ < 0) {
            double best = std::numeric_limits<double>::infinity();
            for (int i = 0; i < count; ++i) {
                if (!cells_[i].open || cells_[i].closed) continue;
                const double score = cells_[i].cost + horizontal(cells_[i].position, goal_);
                if (score < best) { best = score; current_ = i; }
            }
            if (current_ < 0 || expanded_ >= 320) return status_ = Status::Exhausted;
            Cell& cell = cells_[current_];
            cell.closed = true; cell.open = false;
            ++expanded_; direction_ = 0;
            if (current_ != radius * width + radius && horizontal(cell.position, goal_) <= 135.0) {
                Vec3 end;
                ++checks;
                if (probe(cell.position, goal_, end) && std::abs(end.y - goal_.y) <= 90.0f) {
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
        Vec3 grounded;
        ++checks;
        if (!probe(cells_[parent].position, candidate, grounded)) continue;
        const double cost = cells_[parent].cost + horizontal(cells_[parent].position, grounded);
        Cell& cell = cells_[next];
        if (!cell.open || cost < cell.cost) {
            cell.position = grounded; cell.cost = cost; cell.parent = parent; cell.open = true;
        }
    }
    return status_;
}

} // namespace devbridge::navigation
