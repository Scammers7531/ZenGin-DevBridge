// Deterministic property and mutation tests for the portable layers (stage B of the final audit).
// A fixed seed makes every run reproducible; the sanitizer run (SANITIZE=1) turns memory and UB
// errors into failures. These tests do not prove the plugin works in Gothic II.
#include "diagnostics/SampleStats.hpp"
#include "navigation/RoutePlanner.hpp"
#include "protocol/ConfigCheck.hpp"
#include "protocol/RequestEnvelope.hpp"
#include "script/ScriptTrace.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <limits>
#include <string>
#include <vector>

namespace {
int g_checks = 0, g_failures = 0;
void check(bool ok, const char* name) {
    ++g_checks;
    if (!ok) { ++g_failures; std::fprintf(stderr, "FAIL: %s\n", name); }
}

struct Rng {
    std::uint64_t s;
    explicit Rng(std::uint64_t seed) : s(seed ? seed : 0x9E3779B97F4A7C15ull) {}
    std::uint64_t next() { s ^= s << 13; s ^= s >> 7; s ^= s << 17; return s; }
    int range(int lo, int hi) { return lo + static_cast<int>(next() % static_cast<std::uint64_t>(hi - lo + 1)); }
    bool chance(int percent) { return range(1, 100) <= percent; }
};

// ---- request envelope: mutation fuzzing ----
void envelopeFuzz() {
    using namespace devbridge::protocol;
    const std::vector<std::string> corpus = {
        R"({"id":"a1","command":"ping","protocol_version":1})",
        R"({"id":"x.y-z_9","command":"player_state","protocol_version":1,"expires_at_unix_ms":1700000100000})",
        R"({"id":"q","command":"combat_engage","protocol_version":1,"tactics":"adaptive","target_vob_ids":["w1-v1","w1-v2"]})",
        R"({"id":"deep","command":"test_setup","action":"give_item","nested":{"a":[1,2,{"b":null}]}})",
        R"({"id":"ä","command":"ping"})",
    };
    Rng rng(12345);
    const EnvelopeLimits limits;
    int ok = 0, rejected = 0;
    for (int i = 0; i < 40000; ++i) {
        std::string text = corpus[static_cast<std::size_t>(rng.range(0, static_cast<int>(corpus.size()) - 1))];
        const int mutations = rng.range(0, 4);
        for (int m = 0; m < mutations && !text.empty(); ++m) {
            const std::size_t pos = static_cast<std::size_t>(rng.range(0, static_cast<int>(text.size()) - 1));
            switch (rng.range(0, 6)) {
                case 0: text[pos] = static_cast<char>(rng.range(0, 255)); break;
                case 1: text.erase(pos, static_cast<std::size_t>(rng.range(1, 8))); break;
                case 2: text.insert(pos, std::string(static_cast<std::size_t>(rng.range(1, 6)), static_cast<char>(rng.range(1, 255)))); break;
                case 3: text.resize(pos); break;                       // truncated file
                case 4: text.insert(pos, text.substr(0, std::min<std::size_t>(text.size(), 40))); break;
                case 5: text = std::string(static_cast<std::size_t>(rng.range(1, 60)), '[') + text; break;  // nesting
                default: text.push_back('\0'); break;
            }
        }
        const std::uint64_t now = 1700000000000ull + static_cast<std::uint64_t>(rng.range(0, 1000000));
        const EnvelopeResult r = parseRequestEnvelope(text, now, limits);
        if (r.status == EnvelopeStatus::Ok) {
            ++ok;
            check(validRequestId(r.envelope.id) && validCommandName(r.envelope.command), "accepted envelope has valid identity");
            check(r.envelope.protocolVersion == limits.supportedProtocol, "accepted envelope has the supported protocol");
            check(!r.envelope.hasDeadline || (r.envelope.deadlineMs > now && r.envelope.deadlineMs <= now + limits.maxLifetimeMs),
                  "accepted deadline is inside the allowed window");
        } else {
            ++rejected;
            check(r.diagnostic != nullptr, "rejection carries a diagnostic");
        }
    }
    check(ok > 100 && rejected > 100, "fuzz corpus produces both accepted and rejected envelopes");
    // Oversized inputs of several shapes never crash and are TooLarge.
    EnvelopeLimits small; small.maxBytes = 64;
    check(parseRequestEnvelope(std::string(65, ' '), 0, small).status == EnvelopeStatus::TooLarge, "oversized -> TooLarge");
    check(parseRequestEnvelope(std::string(), 0, limits).status == EnvelopeStatus::Malformed, "empty -> Malformed");
    std::string deep(20000, '[');
    check(parseRequestEnvelope(deep, 0, limits).status == EnvelopeStatus::Malformed, "unterminated deep nesting -> Malformed");
}

// ---- config keys ----
void configProperties() {
    using namespace devbridge::protocol;
    Rng rng(777);
    const auto& known = knownConfigKeys();
    check(checkConfigKeys(known).empty(), "all known keys produce no warnings");
    for (int i = 0; i < 3000; ++i) {
        std::string a, b;
        for (int k = rng.range(0, 12); k > 0; --k) a.push_back(static_cast<char>('a' + rng.range(0, 5)));
        for (int k = rng.range(0, 12); k > 0; --k) b.push_back(static_cast<char>('a' + rng.range(0, 5)));
        check(editDistance(a, b) == editDistance(b, a), "edit distance is symmetric");
        check(editDistance(a, a) == 0, "edit distance of identical strings is 0");
        const int d = editDistance(a, b);
        check(d >= std::abs(static_cast<int>(a.size()) - static_cast<int>(b.size())) &&
              d <= static_cast<int>(std::max(a.size(), b.size())), "edit distance bounds");
    }
    std::vector<std::string> junk;
    for (int i = 0; i < 200; ++i) {
        std::string key;
        for (int k = rng.range(0, 40); k > 0; --k) key.push_back(static_cast<char>(rng.range(1, 255)));
        junk.push_back(key);
    }
    const auto warnings = checkConfigKeys(junk);
    check(warnings.size() <= junk.size(), "never more warnings than keys");
}

// ---- planner vs Floyd-Warshall ----
void plannerProperties() {
    using namespace devbridge::navigation;
    Rng rng(2024);
    for (int round = 0; round < 300; ++round) {
        const int n = rng.range(2, 14);
        Graph g;
        for (int i = 0; i < n; ++i) g.addNode(Vec3{static_cast<float>(i), 0, 0});
        std::vector<std::vector<double>> fw(static_cast<std::size_t>(n),
            std::vector<double>(static_cast<std::size_t>(n), std::numeric_limits<double>::infinity()));
        for (int i = 0; i < n; ++i) fw[static_cast<std::size_t>(i)][static_cast<std::size_t>(i)] = 0;
        const int edges = rng.range(0, n * 3);
        for (int e = 0; e < edges; ++e) {
            const int a = rng.range(0, n - 1), b = rng.range(0, n - 1);
            if (a == b) continue;
            const double w = static_cast<double>(rng.range(1, 50));
            g.addEdge(a, b, w);
            fw[static_cast<std::size_t>(a)][static_cast<std::size_t>(b)] =
                std::min(fw[static_cast<std::size_t>(a)][static_cast<std::size_t>(b)], w);
        }
        for (int k = 0; k < n; ++k) for (int i = 0; i < n; ++i) for (int j = 0; j < n; ++j) {
            const double via = fw[static_cast<std::size_t>(i)][static_cast<std::size_t>(k)] + fw[static_cast<std::size_t>(k)][static_cast<std::size_t>(j)];
            if (via < fw[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)]) fw[static_cast<std::size_t>(i)][static_cast<std::size_t>(j)] = via;
        }
        const int s = rng.range(0, n - 1), t = rng.range(0, n - 1);
        const Route r = planRoute(g, s, t);
        const double best = fw[static_cast<std::size_t>(s)][static_cast<std::size_t>(t)];
        if (std::isinf(best)) { check(!r.found, "no route when unreachable"); continue; }
        check(r.found && std::fabs(r.cost - best) < 1e-9, "Dijkstra cost equals Floyd-Warshall");
        bool valid = !r.nodes.empty() && r.nodes.front() == s && r.nodes.back() == t;
        double sum = 0;
        for (std::size_t i = 0; valid && i + 1 < r.nodes.size(); ++i) {
            double w = std::numeric_limits<double>::infinity();
            for (const Edge& e : g.adjacency[static_cast<std::size_t>(r.nodes[i])]) if (e.to == r.nodes[i + 1]) w = std::min(w, e.weight);
            if (std::isinf(w)) valid = false; else sum += w;
        }
        check(valid && std::fabs(sum - r.cost) < 1e-9, "route is a real path whose weights sum to its cost");
        // Blocking an edge of the route never produces a path using that edge.
        if (r.nodes.size() >= 2) {
            PlanOptions options;
            options.blockedEdges.insert({r.nodes[0], r.nodes[1]});
            const Route again = planRoute(g, s, t, options);
            bool usesBlocked = false;
            for (std::size_t i = 0; again.found && i + 1 < again.nodes.size(); ++i)
                if (again.nodes[i] == r.nodes[0] && again.nodes[i + 1] == r.nodes[1]) usesBlocked = true;
            check(!usesBlocked, "blocked edge is never used");
            check(!again.found || again.cost + 1e-9 >= r.cost, "blocking cannot make a route cheaper");
        }
        const auto alternatives = planAlternatives(g, s, t, 3);
        check(alternatives.empty() || std::fabs(alternatives.front().cost - best) < 1e-9, "first alternative is optimal");
        for (std::size_t i = 0; i < alternatives.size(); ++i)
            for (std::size_t j = i + 1; j < alternatives.size(); ++j)
                check(alternatives[i].nodes != alternatives[j].nodes, "alternatives are distinct");
    }
}

// ---- ScriptTrace random call sequences ----
void scriptTraceProperties() {
    using namespace devbridge::script;
    Rng rng(99);
    TraceLimits limits; limits.maxStackDepth = 16; limits.maxFunctions = 32; limits.maxHits = 4; limits.maxRecent = 8;
    ScriptTrace t(limits);
    t.setTracepoints({3, 5});
    t.setRecordRecent(true);
    std::vector<int> shadow;
    for (int i = 0; i < 50000; ++i) {
        if (shadow.empty() || (shadow.size() < 40 && rng.chance(55))) {
            const int p = rng.range(0, 60);
            t.enter(p, static_cast<std::uint64_t>(i), static_cast<std::uint64_t>(i) * 3);
            shadow.push_back(p);
        } else {
            t.exit(shadow.back(), static_cast<std::uint64_t>(i) * 3 + 2);
            shadow.pop_back();
        }
        if (i % 997 == 0) {
            check(t.depth() == shadow.size(), "logical depth equals the number of open calls");
            check(t.currentStack().size() <= limits.maxStackDepth, "stored stack is bounded");
            check(t.functions().size() <= limits.maxFunctions, "function table is bounded");
            check(t.hits().size() <= limits.maxHits, "hits are bounded");
            check(t.recent().size() <= limits.maxRecent, "recent ring is bounded");
        }
    }
    while (!shadow.empty()) { t.exit(shadow.back(), 1u << 30); shadow.pop_back(); }
    check(t.depth() == 0 && t.unbalancedExits() == 0, "balanced sequence ends clean");
}

// ---- statistics ----
void statsProperties() {
    using namespace devbridge::diagnostics;
    Rng rng(5);
    for (int round = 0; round < 500; ++round) {
        std::vector<double> v;
        for (int k = rng.range(0, 200); k > 0; --k) v.push_back(static_cast<double>(rng.range(-1000, 100000)) / 7.0);
        const SampleSummary s = summarize(v);
        if (v.empty()) { check(s.count == 0, "empty summary"); continue; }
        check(s.count == v.size(), "count");
        check(s.min <= s.p50 && s.p50 <= s.p95 && s.p95 <= s.p99 && s.p99 <= s.max, "percentiles are ordered");
        check(s.min <= s.mean + 1e-9 && s.mean <= s.max + 1e-9, "mean is between min and max");
        check(s.stddev >= 0, "stddev is non-negative");
    }
}
}  // namespace

int main() {
    envelopeFuzz();
    configProperties();
    plannerProperties();
    scriptTraceProperties();
    statsProperties();
    std::printf("PropertyFuzz tests: %d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
