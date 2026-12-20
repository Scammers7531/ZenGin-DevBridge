// ZenGin DevBridge — przenośne statystyki wywołań funkcji skryptowych (etap D).
//
// Czysta logika bez nagłówków silnika. Adapter w Diagnostics.ipp podpina się pod interpreter
// (zCParser::DoStack) i wywołuje enter()/exit() z pozycją funkcji na stosie parsera oraz zegarem
// w mikrosekundach. To są tracepointy i liczniki, nie debugger: gra nigdy nie jest zatrzymywana,
// a nazwy funkcji wyznacza adapter z tablicy symboli (założenie: pozycja == offset symbolu funkcji).

#pragma once

#include <cstddef>
#include <cstdint>
#include <deque>
#include <map>
#include <set>
#include <vector>

namespace devbridge::script {

struct FunctionStats {
    std::uint64_t calls = 0;
    std::uint64_t inclusiveUs = 0;
    std::uint64_t maxUs = 0;
    int maxDepth = 0;
    std::uint64_t firstSeenMs = 0;
    std::uint64_t lastSeenMs = 0;
};

struct TraceHit {
    int position = 0;
    std::uint64_t atMs = 0;
    std::vector<int> stack;   // od najstarszej ramki do wywołanej funkcji (włącznie)
};

struct CallRecord {
    int position = 0;
    int depth = 0;
    std::uint64_t atMs = 0;
    std::uint64_t durationUs = 0;
};

struct TraceLimits {
    std::size_t maxFunctions = 4096;
    std::size_t maxHits = 32;
    std::size_t maxRecent = 256;
    std::size_t maxStackDepth = 256;   // głębiej tylko liczymy, nie zapisujemy ramek
    std::size_t maxTracepoints = 8;
};

enum class SortBy { Calls, InclusiveTime, MaxTime };

class ScriptTrace {
public:
    explicit ScriptTrace(const TraceLimits& limits = {}) : limits_(limits) {}
    void reset();
    // Ustawia tracepointy; zwraca false, gdy lista jest za długa.
    bool setTracepoints(const std::set<int>& positions);
    void setRecordRecent(bool value) { recordRecent_ = value; }
    // An empty filter records every function. Stack depth is retained for filtered calls.
    void setFilter(const std::set<int>& positions) { filter_ = positions; }

    // Wejście do funkcji. Zwraca true, gdy pozycja została zarejestrowana (limit nie przekroczony).
    bool enter(int position, std::uint64_t nowMs, std::uint64_t nowUs);
    void exit(int position, std::uint64_t nowUs);

    const std::map<int, FunctionStats>& functions() const { return functions_; }
    const std::vector<TraceHit>& hits() const { return hits_; }
    const std::deque<CallRecord>& recent() const { return recent_; }
    std::vector<int> currentStack() const;
    std::uint64_t totalCalls() const { return totalCalls_; }
    std::uint64_t droppedFunctions() const { return droppedFunctions_; }
    std::uint64_t droppedHits() const { return droppedHits_; }
    std::uint64_t unbalancedExits() const { return unbalancedExits_; }
    int maxDepth() const { return maxDepthSeen_; }
    std::size_t depth() const { return frames_.size() + overflow_; }

    // Najczęściej wywoływane/najdłuższe funkcje (stabilna kolejność: przy remisie rosnąca pozycja).
    std::vector<std::pair<int, FunctionStats>> top(std::size_t count, SortBy by) const;

private:
    struct Frame { int position; std::uint64_t startUs; std::uint64_t atMs; bool counted; };
    TraceLimits limits_;
    bool recordRecent_ = false;
    std::set<int> tracepoints_;
    std::set<int> filter_;
    std::map<int, FunctionStats> functions_;
    std::vector<Frame> frames_;
    std::vector<TraceHit> hits_;
    std::deque<CallRecord> recent_;
    std::uint64_t totalCalls_ = 0, droppedFunctions_ = 0, droppedHits_ = 0, unbalancedExits_ = 0;
    std::size_t overflow_ = 0;   // calls deeper than maxStackDepth (counted, not stored)
    int maxDepthSeen_ = 0;
};

}  // namespace devbridge::script
