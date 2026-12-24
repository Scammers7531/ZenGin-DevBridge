#include "RoutePlanner.hpp"

#include <algorithm>
#include <cmath>
#include <functional>
#include <limits>
#include <queue>

namespace devbridge::navigation {

double distance(const Vec3& a, const Vec3& b) {
    const double dx = static_cast<double>(a.x) - b.x, dy = static_cast<double>(a.y) - b.y,
                 dz = static_cast<double>(a.z) - b.z;
    return std::sqrt(dx * dx + dy * dy + dz * dz);
}

double distanceToSegment(const Vec3& p, const Vec3& a, const Vec3& b) {
    const double abx = static_cast<double>(b.x) - a.x, aby = static_cast<double>(b.y) - a.y,
                 abz = static_cast<double>(b.z) - a.z;
    const double lengthSquared = abx * abx + aby * aby + abz * abz;
    if (lengthSquared <= 1e-12) return distance(p, a);
    const double apx = static_cast<double>(p.x) - a.x, apy = static_cast<double>(p.y) - a.y,
                 apz = static_cast<double>(p.z) - a.z;
    double t = (apx * abx + apy * aby + apz * abz) / lengthSquared;
    t = std::clamp(t, 0.0, 1.0);
    const Vec3 closest{static_cast<float>(a.x + abx * t), static_cast<float>(a.y + aby * t),
                       static_cast<float>(a.z + abz * t)};
    return distance(p, closest);
}

int Graph::addNode(const Vec3& position) {
    positions.push_back(position);
    adjacency.emplace_back();
    return nodeCount() - 1;
}

void Graph::addEdge(int from, int to, double weight) {
    if (from < 0 || to < 0 || from >= nodeCount() || to >= nodeCount()) return;
    if (!std::isfinite(weight) || weight < 0.0) return;
    adjacency[static_cast<std::size_t>(from)].push_back(Edge{to, weight});
}

void Graph::addUndirectedEdge(int a, int b, double weight) {
    addEdge(a, b, weight);
    addEdge(b, a, weight);
}

Route planRoute(const Graph& graph, int start, int goal, const PlanOptions& options) {
    Route route;
    const int n = graph.nodeCount();
    if (start < 0 || goal < 0 || start >= n || goal >= n) return route;
    struct Entry {
        double cost;
        int node;
        bool operator>(const Entry& rhs) const { return cost > rhs.cost; }
    };
    std::priority_queue<Entry, std::vector<Entry>, std::greater<Entry>> open;
    std::vector<double> best(static_cast<std::size_t>(n), std::numeric_limits<double>::infinity());
    std::vector<int> parent(static_cast<std::size_t>(n), -1);
    best[static_cast<std::size_t>(start)] = 0.0;
    open.push(Entry{0.0, start});
    bool reachedGoal = false;
    while (!open.empty()) {
        if (route.expanded >= options.maxExpanded) {
            route.truncated = true;
            break;
        }
        const Entry current = open.top();
        open.pop();
        if (current.cost > best[static_cast<std::size_t>(current.node)]) continue;
        ++route.expanded;
        if (current.node == goal) {
            reachedGoal = true;
            break;
        }
        for (const Edge& edge : graph.adjacency[static_cast<std::size_t>(current.node)]) {
            if (edge.to != goal && edge.to != start && options.blockedNodes.count(edge.to)) continue;
            const std::pair<int, int> key{current.node, edge.to};
            if (options.blockedEdges.count(key)) continue;
            double weight = edge.weight;
            const auto multiplier = options.edgeMultiplier.find(key);
            if (multiplier != options.edgeMultiplier.end() && multiplier->second > 1.0) weight *= multiplier->second;
            const double candidate = current.cost + weight;
            if (candidate < best[static_cast<std::size_t>(edge.to)]) {
                best[static_cast<std::size_t>(edge.to)] = candidate;
                parent[static_cast<std::size_t>(edge.to)] = current.node;
                open.push(Entry{candidate, edge.to});
            }
        }
    }
    if (!reachedGoal) return route;
    route.found = true;
    route.truncated = false;
    route.searchCost = best[static_cast<std::size_t>(goal)];
    for (int node = goal; node >= 0; node = parent[static_cast<std::size_t>(node)]) {
        route.nodes.push_back(node);
        if (node == start) break;
    }
    std::reverse(route.nodes.begin(), route.nodes.end());
    // Rzeczywisty koszt: minimalna waga krawędzi między kolejnymi węzłami.
    for (std::size_t i = 0; i + 1 < route.nodes.size(); ++i) {
        double minimal = std::numeric_limits<double>::infinity();
        for (const Edge& edge : graph.adjacency[static_cast<std::size_t>(route.nodes[i])])
            if (edge.to == route.nodes[i + 1]) minimal = std::min(minimal, edge.weight);
        route.cost += minimal;
    }
    return route;
}

std::vector<Route> planAlternatives(const Graph& graph, int start, int goal, int count,
                                    const PlanOptions& options, double penalty) {
    std::vector<Route> routes;
    PlanOptions working = options;
    const double factor = penalty > 1.0 ? penalty : 2.0;
    const int attempts = std::max(count, 1) * 3;
    for (int attempt = 0; attempt < attempts && static_cast<int>(routes.size()) < count; ++attempt) {
        const Route candidate = planRoute(graph, start, goal, working);
        if (!candidate.found) break;
        const bool duplicate = std::any_of(routes.begin(), routes.end(),
            [&candidate](const Route& known) { return known.nodes == candidate.nodes; });
        if (!duplicate) routes.push_back(candidate);
        bool penalised = false;
        for (std::size_t i = 0; i + 1 < candidate.nodes.size(); ++i) {
            double& multiplier = working.edgeMultiplier[{candidate.nodes[i], candidate.nodes[i + 1]}];
            multiplier = multiplier > 1.0 ? multiplier * factor : factor;
            penalised = true;
        }
        if (!penalised) break;  // start == cel
    }
    return routes;
}

double routeOverlap(const Route& a, const Route& b) {
    if (a.nodes.size() < 2 || b.nodes.size() < 2) return 0.0;
    std::set<std::pair<int, int>> edgesA;
    for (std::size_t i = 0; i + 1 < a.nodes.size(); ++i) edgesA.insert({a.nodes[i], a.nodes[i + 1]});
    std::size_t shared = 0;
    for (std::size_t i = 0; i + 1 < b.nodes.size(); ++i)
        if (edgesA.count({b.nodes[i], b.nodes[i + 1]})) ++shared;
    const std::size_t shorter = std::min(a.nodes.size(), b.nodes.size()) - 1;
    return static_cast<double>(shared) / static_cast<double>(shorter);
}

RouteTracker::RouteTracker(std::vector<Vec3> points, double reachTolerance, double offRouteDistance,
                           std::uint64_t stuckMs, double minProgress)
    : points_(std::move(points)), reachTolerance_(reachTolerance), offRouteDistance_(offRouteDistance),
      stuckMs_(stuckMs), minProgress_(minProgress) {
    if (points_.size() < 2) reached_ = true;
}

void RouteTracker::advanceTo(int index, const Vec3& position) {
    if (reached_ || index <= nextIndex_ || index >= static_cast<int>(points_.size())) return;
    nextIndex_ = index;
    points_[static_cast<std::size_t>(index - 1)] = position;
    initialized_ = false;
}

ProgressUpdate RouteTracker::observe(std::uint64_t nowMs, const Vec3& position) {
    ProgressUpdate update;
    if (reached_) {
        update.status = ProgressStatus::Reached;
        update.nextIndex = static_cast<int>(points_.size());
        return update;
    }
    // Nie zaliczaj dalszego punktu przez ścianę lub na innym piętrze.
    while (nextIndex_ < static_cast<int>(points_.size()) &&
           distance(position, points_[static_cast<std::size_t>(nextIndex_)]) <= reachTolerance_) {
        ++nextIndex_;
        initialized_ = false;
    }
    if (nextIndex_ >= static_cast<int>(points_.size())) {
        reached_ = true;
        update.status = ProgressStatus::Reached;
        update.nextIndex = static_cast<int>(points_.size());
        return update;
    }
    const std::size_t to = static_cast<std::size_t>(nextIndex_);
    const std::size_t from = to - 1;
    update.nextIndex = nextIndex_;
    update.segmentFrom = static_cast<int>(from);
    update.segmentTo = static_cast<int>(to);
    update.distanceToNext = distance(position, points_[to]);
    update.distanceFromRoute = distanceToSegment(position, points_[from], points_[to]);
    if (!initialized_) {
        initialized_ = true;
        bestDistance_ = update.distanceToNext;
        lastProgressMs_ = nowMs;
    } else if (bestDistance_ - update.distanceToNext >= minProgress_) {
        bestDistance_ = update.distanceToNext;
        lastProgressMs_ = nowMs;
    }
    if (update.distanceFromRoute > offRouteDistance_) {
        update.status = ProgressStatus::OffRoute;
        return update;
    }
    if (nowMs >= lastProgressMs_ && nowMs - lastProgressMs_ >= stuckMs_) {
        update.status = ProgressStatus::Stuck;
        return update;
    }
    update.status = ProgressStatus::Advancing;
    return update;
}

double slopeDegrees(double horizontal, double heightDelta) {
    if (!(horizontal > 0.0) || !std::isfinite(horizontal) || !std::isfinite(heightDelta)) return 0.0;
    return std::atan2(heightDelta, horizontal) * 180.0 / 3.14159265358979323846;
}

TerrainClass classifyTerrain(double horizontal, double heightDelta, bool groundAheadFound,
                             const TerrainThresholds& t) {
    if (!groundAheadFound) return TerrainClass::Drop;  // brak podłoża w zasięgu pomiaru
    if (!(horizontal > 0.0) || !std::isfinite(horizontal) || !std::isfinite(heightDelta)) return TerrainClass::Unknown;
    if (heightDelta <= -t.dropDelta) return TerrainClass::Drop;
    const double magnitude = std::fabs(heightDelta);
    if (magnitude <= t.flatDelta) return TerrainClass::Flat;
    const double slope = std::fabs(slopeDegrees(horizontal, heightDelta));
    if (slope > t.maxWalkableSlopeDeg) return heightDelta > 0.0 ? TerrainClass::SteepSlope : TerrainClass::Drop;
    if (magnitude <= t.stepDelta && horizontal <= 60.0) return TerrainClass::Step;
    return TerrainClass::GentleSlope;
}

const char* toString(TerrainClass terrain) {
    switch (terrain) {
        case TerrainClass::Flat: return "flat";
        case TerrainClass::GentleSlope: return "gentle_slope";
        case TerrainClass::Step: return "step";
        case TerrainClass::SteepSlope: return "steep_slope";
        case TerrainClass::Drop: return "drop";
        default: return "unknown";
    }
}

}  // namespace devbridge::navigation
