#include "navigation/RouteSupervisor.hpp"

#include <algorithm>
#include <cmath>

namespace devbridge::navigation {

bool MotionWatchdog::stalled(std::uint64_t now, const Vec3& position) {
    const double moved = std::hypot(static_cast<double>(position.x) - anchor_.x,
                                    static_cast<double>(position.z) - anchor_.z);
    if (!initialized_ || now < lastMovement_ || moved >= 30.0) {
        initialized_ = true;
        lastMovement_ = now;
        anchor_ = position;
        return false;
    }
    return now - lastMovement_ >= 8000;
}

namespace {
std::pair<int, int> undirectedKey(int a, int b) { return a < b ? std::make_pair(a, b) : std::make_pair(b, a); }
}  // namespace

const char* toString(PassageKind kind) {
    switch (kind) {
        case PassageKind::Door: return "door";
        case PassageKind::Ladder: return "ladder";
        case PassageKind::Stairs: return "stairs";
    }
    return "unknown";
}

const char* toString(SupervisorAction action) {
    switch (action) {
        case SupervisorAction::Replanned: return "replanned";
        case SupervisorAction::PassageBlocked: return "passage_blocked";
        case SupervisorAction::NoAlternative: return "no_alternative";
        case SupervisorAction::ReplanLimit: return "replan_limit";
    }
    return "unknown";
}

RouteSupervisor::RouteSupervisor(Graph graph, int target, std::vector<Passage> passages, SupervisorOptions options)
    : graph_(std::move(graph)), target_(target), passages_(std::move(passages)), options_(options) {}

const Passage* RouteSupervisor::findPassage(int a, int b) const {
    const auto key = undirectedKey(a, b);
    for (const Passage& passage : passages_)
        if (undirectedKey(passage.from, passage.to) == key) return &passage;
    return nullptr;
}

std::vector<std::pair<int, const Passage*>> RouteSupervisor::passagesOnRoute(const Route& route) const {
    std::vector<std::pair<int, const Passage*>> result;
    for (std::size_t i = 0; i + 1 < route.nodes.size(); ++i)
        if (const Passage* passage = findPassage(route.nodes[i], route.nodes[i + 1]))
            result.emplace_back(static_cast<int>(i), passage);
    return result;
}

SupervisorDecision RouteSupervisor::onFailure(int segmentFrom, int segmentTo, int currentNode) {
    SupervisorDecision decision;
    decision.blockedFrom = segmentFrom;
    decision.blockedTo = segmentTo;
    if (const Passage* passage = findPassage(segmentFrom, segmentTo)) {
        decision.hasPassage = true;
        decision.passage = *passage;
        const auto key = undirectedKey(segmentFrom, segmentTo);
        if (options_.passagePolicy == PassagePolicy::Report && reported_.insert(key).second) {
            decision.action = SupervisorAction::PassageBlocked;
            return decision;
        }
    }
    if (replans_ >= options_.maxReplans) {
        decision.action = SupervisorAction::ReplanLimit;
        return decision;
    }
    blocked_.insert({segmentFrom, segmentTo});
    blocked_.insert({segmentTo, segmentFrom});
    ++replans_;
    PlanOptions plan;
    plan.maxExpanded = options_.maxExpanded;
    plan.blockedEdges = blocked_;
    decision.route = planRoute(graph_, currentNode, target_, plan);
    decision.action = decision.route.found ? SupervisorAction::Replanned : SupervisorAction::NoAlternative;
    return decision;
}

}  // namespace devbridge::navigation
