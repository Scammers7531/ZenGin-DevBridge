#pragma once
#include "navigation/RoutePlanner.hpp"
#include <algorithm>
#include <cmath>
#include <functional>
#include <vector>

namespace devbridge::navigation {

// A place where the goal's floor ends above a lower floor. Positions are at
// floor level. The scan only proposes places: the engine still decides whether
// the character can climb there.
struct Ledge {
    Vec3 foot{}, inward{};
    float rise = 0.0f;
    double cost = 0.0;
};

// Walks outwards from the goal over its floor until that floor drops. Work is
// split into small steps, so geometry probes stay off the frame budget.
class LedgeScan {
public:
    // Returns the floor below a point given at floor level, or false for none.
    using Floor = std::function<bool(const Vec3&, float&)>;
    static constexpr float minRise = 50.0f, maxRise = 320.0f, spacing = 40.0f;
    static constexpr int directions = 16, reach = 15;

    LedgeScan(Vec3 goalFloor, Vec3 playerFloor) : goal_(goalFloor), player_(playerFloor), height_(goalFloor.y) {}

    // Returns true when every direction has been examined.
    bool step(const Floor& floor, int probes) {
        while (probes-- > 0 && direction_ < directions) {
            const double angle = direction_ * 6.283185307179586 / directions;
            const float dx = static_cast<float>(std::cos(angle)), dz = static_cast<float>(std::sin(angle));
            // Prefer room in front of the edge, then accept standing close to it.
            const float away = spacing * static_cast<float>(distance_) + (lower_ == 1 ? 60.0f : lower_ == 2 ? 30.0f : 0.0f);
            float height = 0.0f;
            if (!floor({goal_.x + dx * away, height_, goal_.z + dz * away}, height)) {
                if (lower_ == 1) lower_ = 2; else next();
                continue;
            }
            const float drop = height_ - height;
            if (lower_) {
                // The character must be able to stand in front of the edge.
                const bool usable = std::abs(drop - drop_) <= 90.0f && drop >= minRise && drop <= maxRise &&
                    std::abs(height - player_.y) <= 250.0f;
                if (!usable && lower_ == 1) { lower_ = 2; continue; }
                if (usable) {
                    const Vec3 foot{goal_.x + dx * away, height, goal_.z + dz * away};
                    ledges_.push_back({foot, {-dx, 0.0f, -dz}, drop,
                        std::hypot(static_cast<double>(foot.x) - player_.x, static_cast<double>(foot.z) - player_.z) +
                        2.0 * std::abs(height - player_.y) + 0.5 * away});
                }
                next(); continue;
            }
            if (drop >= minRise) {
                if (drop > maxRise) { next(); continue; }
                drop_ = drop; lower_ = 1; continue;
            }
            if (drop < -minRise || ++distance_ > reach) { next(); continue; }
            height_ = height;
        }
        return direction_ >= directions;
    }

    // Cheapest first, at most `limit`, without near duplicates of one place.
    std::vector<Ledge> best(std::size_t limit = 4) const {
        std::vector<Ledge> sorted = ledges_, result;
        std::sort(sorted.begin(), sorted.end(), [](const Ledge& a, const Ledge& b) { return a.cost < b.cost; });
        for (const Ledge& ledge : sorted) {
            if (result.size() >= limit) break;
            if (std::none_of(result.begin(), result.end(), [&](const Ledge& other) {
                    return distance(other.foot, ledge.foot) < 80.0; })) result.push_back(ledge);
        }
        return result;
    }

private:
    void next() { ++direction_; distance_ = 1; lower_ = 0; height_ = goal_.y; }
    Vec3 goal_, player_;
    float height_, drop_ = 0.0f;
    int direction_ = 0, distance_ = 1, lower_ = 0;
    std::vector<Ledge> ledges_;
};

} // namespace devbridge::navigation
