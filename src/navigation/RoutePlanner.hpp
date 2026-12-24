// ZenGin DevBridge — przenośny planer tras i monitor postępu (v0.5.5).
//
// Czysta logika bez nagłówków silnika: Dijkstra na grafie punktów WayNet z listami
// omijanych węzłów i krawędzi, trasy alternatywne metodą kar oraz monitor postępu
// wykrywający zejście z trasy i utknięcie. Graf buduje adapter w Diagnostics.ipp.
// Trasa w grafie nie dowodzi fizycznej przechodniości (patrz docs/ROADMAP.md).

#pragma once

#include <cstddef>
#include <cstdint>
#include <map>
#include <set>
#include <utility>
#include <vector>

namespace devbridge::navigation {

struct Vec3 {
    float x = 0.0f, y = 0.0f, z = 0.0f;
};

double distance(const Vec3& a, const Vec3& b);
// Odległość punktu od odcinka a-b w 3D.
double distanceToSegment(const Vec3& p, const Vec3& a, const Vec3& b);

struct Edge {
    int to = 0;
    double weight = 0.0;
};

struct Graph {
    std::vector<Vec3> positions;
    std::vector<std::vector<Edge>> adjacency;  // krawędzie skierowane
    int nodeCount() const { return static_cast<int>(positions.size()); }
    int addNode(const Vec3& position);
    void addEdge(int from, int to, double weight);
    void addUndirectedEdge(int a, int b, double weight);
};

struct PlanOptions {
    int maxExpanded = 20000;
    std::set<int> blockedNodes;                         // start i cel nigdy nie są blokowane
    std::set<std::pair<int, int>> blockedEdges;         // krawędzie skierowane
    std::map<std::pair<int, int>, double> edgeMultiplier;  // kary dla krawędzi (>= 1)
};

struct Route {
    bool found = false;
    bool truncated = false;     // przerwano z powodu maxExpanded
    double cost = 0.0;          // suma rzeczywistych wag krawędzi
    double searchCost = 0.0;    // koszt z karami użyty do wyboru trasy
    int expanded = 0;
    std::vector<int> nodes;
};

Route planRoute(const Graph& graph, int start, int goal, const PlanOptions& options = {});

// Zwraca do `count` różnych tras: pierwsza jest najkrótsza, kolejne wyznaczane z karą
// `penalty` (>1) dla krawędzi użytych wcześniej. Duplikaty są pomijane.
std::vector<Route> planAlternatives(const Graph& graph, int start, int goal, int count,
                                    const PlanOptions& options = {}, double penalty = 2.0);

// Udział wspólnych krawędzi (skierowanych) względem krótszej z tras, 0..1.
double routeOverlap(const Route& a, const Route& b);

enum class ProgressStatus { Advancing, Reached, OffRoute, Stuck };

struct ProgressUpdate {
    ProgressStatus status = ProgressStatus::Advancing;
    int nextIndex = 1;               // indeks punktu, do którego zmierza postać
    double distanceToNext = 0.0;
    double distanceFromRoute = 0.0;  // od bieżącego odcinka trasy
    int segmentFrom = 0;             // dla Stuck/OffRoute: odcinek problemu
    int segmentTo = 1;
};

class RouteTracker {
public:
    RouteTracker(std::vector<Vec3> points, double reachTolerance, double offRouteDistance,
                 std::uint64_t stuckMs, double minProgress = 10.0);
    ProgressUpdate observe(std::uint64_t nowMs, const Vec3& position);
    // The caller took a proven shortcut past earlier points: the corridor now starts at position.
    void advanceTo(int index, const Vec3& position);
    int nextIndex() const { return nextIndex_; }
    bool reached() const { return reached_; }

private:
    std::vector<Vec3> points_;
    double reachTolerance_;
    double offRouteDistance_;
    std::uint64_t stuckMs_;
    double minProgress_;
    int nextIndex_ = 1;
    bool reached_ = false;
    bool initialized_ = false;
    double bestDistance_ = 0.0;
    std::uint64_t lastProgressMs_ = 0;
};

// Ocena terenu przed postacią z dwóch pomiarów wysokości podłoża (obecna pozycja i punkt
// `horizontal` jednostek dalej). To heurystyka na podstawie raycastów, nie dowód przechodniości.
enum class TerrainClass { Unknown, Flat, GentleSlope, Step, SteepSlope, Drop };

struct TerrainThresholds {
    double flatDelta = 15.0;        // |różnica| poniżej: płasko
    double stepDelta = 60.0;        // do tej różnicy, przy krótkim dystansie, to stopień/schodek
    double maxWalkableSlopeDeg = 45.0;
    double dropDelta = 150.0;       // spadek większy niż to: przepaść/zeskok
};

TerrainClass classifyTerrain(double horizontal, double heightDelta, bool groundAheadFound,
                             const TerrainThresholds& thresholds = {});
double slopeDegrees(double horizontal, double heightDelta);
const char* toString(TerrainClass terrain);

}  // namespace devbridge::navigation
