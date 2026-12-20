#include "navigation/RouteSupervisor.hpp"

#include <cstdio>
#include <set>

using namespace devbridge::navigation;

namespace {
int g_failures = 0, g_checks = 0;
void check(bool ok, const char* name) {
    ++g_checks;
    if (!ok) { ++g_failures; std::fprintf(stderr, "FAIL: %s\n", name); }
}

// Grid W x H, 4-neighbour undirected edges of weight 100. Node id = y * W + x.
Graph grid(int w, int h) {
    Graph g;
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) g.addNode({static_cast<float>(x * 100), static_cast<float>(y * 100), 0.0f});
    for (int y = 0; y < h; ++y)
        for (int x = 0; x < w; ++x) {
            if (x + 1 < w) g.addUndirectedEdge(y * w + x, y * w + x + 1, 100.0);
            if (y + 1 < h) g.addUndirectedEdge(y * w + x, (y + 1) * w + x, 100.0);
        }
    return g;
}

std::pair<int, int> key(int a, int b) { return a < b ? std::make_pair(a, b) : std::make_pair(b, a); }

struct SimResult {
    bool reached = false;
    int replans = 0;
    int passageReports = 0;
    std::string endReason;
};

// Walks a route; an edge in `physicallyBlocked` makes the walker get stuck. A reported passage is
// "opened" (removed from the blocked set) as the client would do with vob_interact, then the walk resumes.
SimResult simulate(const Graph& graph, int start, int target, std::set<std::pair<int, int>> physicallyBlocked,
                   const std::vector<Passage>& passages, SupervisorOptions options) {
    SimResult result;
    RouteSupervisor supervisor(graph, target, passages, options);
    Route route = planRoute(graph, start, target);
    if (!route.found) { result.endReason = "no_initial_route"; return result; }
    std::size_t i = 0;
    int guard = 0;
    while (guard++ < 500) {
        if (i + 1 >= route.nodes.size()) { result.reached = route.nodes.back() == target; result.endReason = "reached"; break; }
        const int from = route.nodes[i], to = route.nodes[i + 1];
        if (physicallyBlocked.count(key(from, to))) {
            const SupervisorDecision d = supervisor.onFailure(from, to, from);
            if (d.action == SupervisorAction::PassageBlocked) {
                ++result.passageReports;
                physicallyBlocked.erase(key(from, to));   // client opened the door / used the ladder
                continue;                                  // retry the same edge
            }
            if (d.action != SupervisorAction::Replanned) { result.endReason = toString(d.action); break; }
            route = d.route;
            i = 0;
            continue;
        }
        ++i;
    }
    result.replans = supervisor.replans();
    return result;
}
}  // namespace

int main() {
    {
        DetourHistory history;
        check(history.accept({0, 0, 0}, {500, 0, 0}), "first detour accepted");
        check(history.accept({-100, 0, 0}, {500, 0, 0}), "temporary retreat accepted");
        check(!history.accept({-30, 0, 0}, {500, 0, 0}), "repeated detour without progress rejected");
        check(history.accept({110, 0, 0}, {500, 0, 0}), "improved distance accepted");
        check(history.accept({0, 300, 0}, {500, 300, 0}), "different floor accepted");
        check(history.accept({0, 0, 0}, {0, 0, 500}), "different destination accepted");
    }
    {
        MotionWatchdog motion;
        check(!motion.stalled(1000, {0, 0, 0}), "movement watch starts");
        check(!motion.stalled(8999, {0, 100, 0}), "vertical changes do not count as walking");
        check(motion.stalled(9000, {0, 100, 0}), "stationary movement expires");
        check(!motion.stalled(9001, {30, 0, 0}), "physical movement resets deadline");
        check(!motion.stalled(16999, {35, 0, 0}), "small displacement remains within deadline");
        check(motion.stalled(17001, {35, 0, 0}), "steering changes cannot reset deadline");
        motion.reset();
        check(!motion.stalled(20000, {35, 0, 0}), "explicit reset starts a new watch");
        check(!motion.stalled(100, {35, 0, 0}), "clock rollback starts a new watch");
    }
    Graph g = grid(4, 3);   // ids 0..11, start 0 (0,0), target 11 (3,2)
    check(planRoute(g, 0, 11).found, "baseline route exists");

    // 1. No obstacles: no replans.
    SimResult r = simulate(g, 0, 11, {}, {}, {});
    check(r.reached && r.replans == 0, "clear route reached without replans");

    // 2. One blocked edge on the first route: one replan, still reaches.
    const Route first = planRoute(g, 0, 11);
    const std::set<std::pair<int, int>> blockOne = {key(first.nodes[1], first.nodes[2])};
    r = simulate(g, 0, 11, blockOne, {}, {});
    check(r.reached && r.replans == 1, "one blocked edge needs one replan");

    // 3. Replan limit.
    std::set<std::pair<int, int>> many;
    for (int y = 0; y < 3; ++y) many.insert(key(y * 4 + 1, y * 4 + 2));   // wall between columns 1 and 2
    SupervisorOptions two; two.maxReplans = 2;
    r = simulate(g, 0, 11, many, {}, two);
    check(!r.reached && r.endReason == "replan_limit" && r.replans == 2, "wall exhausts the replan limit");

    // 4. Same wall with enough replans: no alternative exists.
    SupervisorOptions ten; ten.maxReplans = 10;
    r = simulate(g, 0, 11, many, {}, ten);
    check(!r.reached && r.endReason == "no_alternative", "complete wall gives no_alternative");

    // 5. Door passage on the only edge: reported, opened, then reached without replanning.
    Graph corridor = grid(5, 1);   // 0-1-2-3-4
    Passage door{2, 3, PassageKind::Door, "DOOR_1"};
    r = simulate(corridor, 0, 4, {key(2, 3)}, {door}, {});
    check(r.reached && r.passageReports == 1 && r.replans == 0, "door reported once and then passable");

    // 6. A door that stays blocked after being reported: second failure blocks the edge; corridor has no alternative.
    {
        RouteSupervisor s(corridor, 4, {door}, {});
        SupervisorDecision d1 = s.onFailure(2, 3, 2);
        check(d1.action == SupervisorAction::PassageBlocked && d1.hasPassage && d1.passage.vobName == "DOOR_1", "first failure reports passage");
        check(d1.passage.kind == PassageKind::Door, "passage kind is door");
        SupervisorDecision d2 = s.onFailure(2, 3, 2);
        check(d2.action == SupervisorAction::NoAlternative && s.replans() == 1, "second failure blocks edge");
        check(s.blockedEdges().count({2, 3}) == 1 && s.blockedEdges().count({3, 2}) == 1, "both directions blocked");
    }

    // 7. Avoid policy skips the report and reroutes through a detour.
    {
        Graph ring = grid(3, 2);    // 0 1 2 / 3 4 5
        Passage ladder{0, 1, PassageKind::Ladder, "LADDER_1"};
        SupervisorOptions avoid; avoid.passagePolicy = PassagePolicy::Avoid;
        RouteSupervisor s(ring, 2, {ladder}, avoid);
        SupervisorDecision d = s.onFailure(0, 1, 0);
        check(d.action == SupervisorAction::Replanned && d.route.found, "avoid policy replans immediately");
        bool usesBlocked = false;
        for (std::size_t i = 0; i + 1 < d.route.nodes.size(); ++i)
            if (key(d.route.nodes[i], d.route.nodes[i + 1]) == key(0, 1)) usesBlocked = true;
        check(!usesBlocked && d.route.nodes.front() == 0 && d.route.nodes.back() == 2, "detour avoids the blocked passage");
        check(d.hasPassage && d.passage.kind == PassageKind::Ladder, "decision carries the passage");
    }

    // 8. passagesOnRoute annotation.
    {
        Graph line = grid(4, 1);
        std::vector<Passage> ps = {{1, 2, PassageKind::Stairs, "ST"}, {2, 3, PassageKind::Door, "D"}};
        RouteSupervisor s(line, 3, ps, {});
        const Route route = planRoute(line, 0, 3);
        const auto ann = s.passagesOnRoute(route);
        check(ann.size() == 2 && ann[0].first == 1 && ann[1].first == 2, "annotation indices");
        check(ann[0].second->kind == PassageKind::Stairs && ann[1].second->vobName == "D", "annotation content");
        check(s.findPassage(3, 2) != nullptr && s.findPassage(0, 1) == nullptr, "passage lookup is undirected");
    }

    // 9. Passage failure does not consume the replan budget when reported.
    {
        Graph line = grid(3, 1);
        SupervisorOptions one; one.maxReplans = 1;
        RouteSupervisor s(line, 2, {{0, 1, PassageKind::Door, "D"}}, one);
        s.onFailure(0, 1, 0);
        check(s.replans() == 0, "reported passage does not count as replan");
    }

    // 10. Larger simulated graph: random-like diagonal wall with a gap, several failures, reaches.
    {
        Graph big = grid(8, 8);
        std::set<std::pair<int, int>> wall;
        for (int y = 0; y < 8; ++y) if (y != 6) wall.insert(key(y * 8 + 3, y * 8 + 4));   // gap at row 6
        SupervisorOptions many2; many2.maxReplans = 12;
        r = simulate(big, 0, 63, wall, {}, many2);
        check(r.reached, "wall with a gap is eventually bypassed");
        check(r.replans >= 1 && r.replans <= 12, "replans counted");
    }

    check(std::string(toString(SupervisorAction::ReplanLimit)) == "replan_limit", "toString action");
    check(std::string(toString(PassageKind::Ladder)) == "ladder", "toString kind");
    std::printf("RouteSupervisor: %d/%d checks passed\n", g_checks - g_failures, g_checks);
    return g_failures == 0 ? 0 : 1;
}
