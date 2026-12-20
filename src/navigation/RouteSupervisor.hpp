#pragma once
// Portable route supervision: re-planning after a blocked segment and handling of passages
// (doors, ladders, stairs) that sit on graph edges. No engine dependencies; the plugin adapter
// builds the Graph and the passage list from the loaded world.
//
// A graph route is not a walkability proof. The supervisor only reacts to observed failures
// reported by RouteTracker (stuck / off route); it never teleports and never forces a passage open.

#include <set>
#include <cstdint>
#include <string>
#include <utility>
#include <vector>

#include "navigation/RoutePlanner.hpp"

namespace devbridge::navigation {

// Measures physical displacement independently of the current steering target.
class MotionWatchdog {
public:
    bool stalled(std::uint64_t now, const Vec3& position);
    void reset() { initialized_ = false; }
private:
    bool initialized_ = false;
    std::uint64_t lastMovement_ = 0;
    Vec3 anchor_;
};

// Reject repeated local searches from the same area towards the same destination
// when they have not improved the best distance. Retreating once remains valid.
class DetourHistory {
public:
    bool accept(const Vec3& start, const Vec3& destination);
private:
    struct Attempt { Vec3 start, destination; double distance; };
    std::vector<Attempt> attempts_;
};

enum class PassageKind { Door, Ladder, Stairs };
const char* toString(PassageKind kind);

struct Passage {
    int from = 0;   // undirected: matches an edge in either direction
    int to = 0;
    PassageKind kind = PassageKind::Door;
    std::string vobName;
};

// Report: the first failure on a passage edge is reported to the caller (who may use the normal
// interaction commands) without blocking the edge. Avoid: the edge is blocked at once.
enum class PassagePolicy { Report, Avoid };

struct SupervisorOptions {
    int maxReplans = 3;
    PassagePolicy passagePolicy = PassagePolicy::Report;
    int maxExpanded = 20000;
};

enum class SupervisorAction { Replanned, PassageBlocked, NoAlternative, ReplanLimit };
const char* toString(SupervisorAction action);

struct SupervisorDecision {
    SupervisorAction action = SupervisorAction::NoAlternative;
    Route route;                    // valid for Replanned
    int blockedFrom = -1;
    int blockedTo = -1;
    bool hasPassage = false;
    Passage passage;                // valid when hasPassage
};

class RouteSupervisor {
public:
    RouteSupervisor(Graph graph, int target, std::vector<Passage> passages, SupervisorOptions options = {});

    // `segmentFrom`/`segmentTo` is the edge on which progress stopped, `currentNode` the node the
    // new route starts from (usually the nearest graph node to the player).
    SupervisorDecision onFailure(int segmentFrom, int segmentTo, int currentNode);

    int replans() const { return replans_; }
    const std::set<std::pair<int, int>>& blockedEdges() const { return blocked_; }
    const Passage* findPassage(int a, int b) const;
    // Annotates the nodes of a route: indices i such that edge nodes[i]->nodes[i+1] carries a passage.
    std::vector<std::pair<int, const Passage*>> passagesOnRoute(const Route& route) const;

private:
    Graph graph_;
    int target_;
    std::vector<Passage> passages_;
    SupervisorOptions options_;
    std::set<std::pair<int, int>> blocked_;
    std::set<std::pair<int, int>> reported_;
    int replans_ = 0;
};

}  // namespace devbridge::navigation
