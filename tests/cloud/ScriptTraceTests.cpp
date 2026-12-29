#include "script/ParserFrames.hpp"
#include "script/ScriptTrace.hpp"

#include <cstdio>

using namespace devbridge::script;

namespace {
int g_failures = 0, g_checks = 0;
void check(bool ok, const char* name) {
    ++g_checks;
    if (!ok) { ++g_failures; std::fprintf(stderr, "FAIL: %s\n", name); }
}
}  // namespace

int main() {
    {
        ScriptTrace t;
        t.setFilter({20});
        t.setRecordRecent(true);
        t.setTracepoints({20});
        t.enter(10, 0, 0); t.enter(20, 1, 1); t.exit(20, 3); t.exit(10, 5);
        check(t.functions().size() == 1 && t.functions().at(20).calls == 1, "filter limits statistics");
        check(t.hits().size() == 1 && t.hits()[0].stack == std::vector<int>({10, 20}), "filter preserves caller stack");
        check(t.recent().size() == 1 && t.recent()[0].position == 20, "recent calls respect filter");
        t.reset();
        t.enter(10, 0, 0); t.exit(10, 1);
        check(t.functions().empty() && t.depth() == 0, "reset preserves filter");
    }
    {   // liczniki, czasy i głębokość
        ScriptTrace t;
        t.enter(100, 1, 1000); t.enter(200, 1, 1100); t.exit(200, 1400); t.enter(200, 2, 1500); t.exit(200, 1600); t.exit(100, 2000);
        check(t.totalCalls() == 3 && t.functions().at(200).calls == 2, "call counts");
        check(t.functions().at(200).inclusiveUs == 400 && t.functions().at(200).maxUs == 300, "inclusive and max time");
        check(t.functions().at(100).inclusiveUs == 1000 && t.maxDepth() == 2 && t.depth() == 0, "outer time, depth and balanced stack");
        check(t.functions().at(200).maxDepth == 2 && t.functions().at(100).maxDepth == 1, "per-function max depth");
        check(t.functions().at(100).firstSeenMs == 1 && t.functions().at(200).lastSeenMs == 2, "first and last seen");
    }
    {   // tracepointy zapisują stos
        ScriptTrace t;
        check(t.setTracepoints({300}), "tracepoint accepted");
        t.enter(10, 5, 0); t.enter(20, 6, 1); t.enter(300, 7, 2); t.exit(300, 3); t.exit(20, 4); t.exit(10, 5);
        check(t.hits().size() == 1 && t.hits()[0].position == 300 && t.hits()[0].stack == std::vector<int>({10, 20, 300}), "tracepoint captures the call stack");
        check(t.hits()[0].atMs == 7, "tracepoint timestamp");
    }
    {   // limity tracepointów i trafień
        TraceLimits limits; limits.maxHits = 2; limits.maxTracepoints = 2;
        ScriptTrace t(limits);
        check(!t.setTracepoints({1, 2, 3}), "too many tracepoints rejected");
        t.setTracepoints({1});
        for (int i = 0; i < 5; ++i) { t.enter(1, i, i); t.exit(1, i + 1); }
        check(t.hits().size() == 2 && t.droppedHits() == 3, "hit list is bounded and counts drops");
    }
    {   // limit liczby funkcji
        TraceLimits limits; limits.maxFunctions = 3;
        ScriptTrace t(limits);
        for (int i = 0; i < 6; ++i) { t.enter(i, 0, i); t.exit(i, i + 1); }
        check(t.functions().size() == 3 && t.droppedFunctions() == 3 && t.totalCalls() == 6, "function table is bounded");
        check(t.depth() == 0, "dropped functions keep enter/exit balanced");
    }
    {   // niezrównoważone wyjścia
        ScriptTrace t;
        t.exit(5, 10);
        check(t.unbalancedExits() == 1, "exit without enter is counted");
        t.enter(1, 0, 0); t.enter(2, 0, 1); t.enter(3, 0, 2);
        t.exit(1, 10);   // pomija ramki 2 i 3
        check(t.depth() == 0 && t.unbalancedExits() == 3, "exit of an outer frame closes skipped inner frames");
    }
    {   // głębokość powyżej limitu stosu
        TraceLimits limits; limits.maxStackDepth = 4;
        ScriptTrace t(limits);
        for (int i = 0; i < 10; ++i) t.enter(i, 0, i);
        check(t.depth() == 10 && t.maxDepth() == 10, "deep recursion is still tracked");
        for (int i = 9; i >= 0; --i) t.exit(i, 100);
        check(t.depth() == 0, "deep stack unwinds");
    }
    {   // memory bound: stored frames never exceed maxStackDepth; hit stacks are bounded too
        TraceLimits limits; limits.maxStackDepth = 8;
        ScriptTrace t(limits);
        t.setTracepoints({999});
        for (int i = 0; i < 100000; ++i) t.enter(i % 50, 0, i);
        t.enter(999, 1, 1);
        check(t.currentStack().size() <= 8, "stored frames are bounded by maxStackDepth");
        check(t.depth() == 100001, "logical depth is still counted");
        check(t.hits().size() == 1 && t.hits()[0].stack.size() <= 8, "deep tracepoint hit is recorded with a bounded stack");
        for (int i = 0; i < 100001; ++i) t.exit(i == 0 ? 999 : (100000 - i) % 50, 10);
        check(t.depth() == 0 && t.unbalancedExits() == 0, "overflow frames unwind without unbalanced exits");
    }
    {   // recent ring buffer keeps the newest records only
        TraceLimits limits; limits.maxRecent = 4;
        ScriptTrace t(limits);
        t.setRecordRecent(true);
        for (int i = 0; i < 10; ++i) { t.enter(i, 0, 0); t.exit(i, 5); }
        check(t.recent().size() == 4 && t.recent().front().position == 6 && t.recent().back().position == 9, "recent keeps newest 4");
    }
    {   // top
        ScriptTrace t;
        for (int i = 0; i < 3; ++i) { t.enter(7, 0, 0); t.exit(7, 10); }
        t.enter(5, 0, 0); t.exit(5, 500);
        t.enter(9, 0, 0); t.exit(9, 3);
        const auto byCalls = t.top(2, SortBy::Calls);
        check(byCalls.size() == 2 && byCalls[0].first == 7, "top by calls");
        const auto byTime = t.top(1, SortBy::InclusiveTime);
        check(byTime.size() == 1 && byTime[0].first == 5, "top by inclusive time");
        check(t.top(1, SortBy::MaxTime)[0].first == 5, "top by max time");
        ScriptTrace tie; tie.enter(8, 0, 0); tie.exit(8, 1); tie.enter(4, 0, 0); tie.exit(4, 1);
        check(tie.top(2, SortBy::Calls)[0].first == 4, "ties are ordered by position");
    }
    {   // ostatnie wywołania i reset
        TraceLimits limits; limits.maxRecent = 3;
        ScriptTrace t(limits);
        t.setRecordRecent(true);
        t.setTracepoints({2});
        for (int i = 0; i < 5; ++i) { t.enter(i, i, i * 10); t.exit(i, i * 10 + 4); }
        check(t.recent().size() == 3 && t.recent().front().position == 2 && t.recent().back().durationUs == 4, "recent ring keeps the newest calls");
        t.reset();
        check(t.totalCalls() == 0 && t.functions().empty() && t.hits().empty(), "reset clears statistics");
        t.enter(2, 0, 0);
        check(t.hits().size() == 1, "reset keeps tracepoints");
    }
    {   // machine stack frames: nested calls have lower addresses
        ParserFrames frames;
        int position = 0;
        frames.enter(1000, 1); frames.enter(912, 2); frames.enter(824, 3);
        check(frames.leave(824, position) && position == 3 && frames.leave(912, position) && position == 2, "nested returns match");
        check(!frames.leave(912, position) && frames.depth() == 1, "an unknown return changes nothing below it");
        frames.enter(912, 4); frames.enter(824, 5);              // both are abandoned by an exception
        check(frames.leave(1000, position) && position == 1 && frames.depth() == 0, "an outer return drops abandoned calls");
        frames.enter(912, 6); frames.enter(912, 7);              // the same place on the stack is reused
        check(frames.depth() == 1 && frames.leave(912, position) && position == 7, "a reused address replaces the abandoned call");
        check(!frames.leave(2000, position), "a return of a call from before the trace is ignored");
    }
    std::printf("ScriptTrace tests: %d checks, %d failures\n", g_checks, g_failures);
    return g_failures == 0 ? 0 : 1;
}
