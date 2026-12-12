#include "diagnostics/SampleStats.hpp"

#include <cmath>
#include <cstdio>

using namespace devbridge::diagnostics;

namespace {
int g_failures = 0, g_checks = 0;
void check(bool ok, const char* name) {
    ++g_checks;
    if (!ok) { ++g_failures; std::fprintf(stderr, "FAIL: %s\n", name); }
}
bool near(double a, double b) { return std::fabs(a - b) < 1e-9; }
}  // namespace

int main() {
    SampleSummary empty = summarize({});
    check(empty.count == 0 && empty.max == 0 && empty.p95 == 0, "empty summary is zeros");

    SampleSummary one = summarize({16.0});
    check(one.count == 1 && one.min == 16 && one.max == 16 && one.p50 == 16 && one.p99 == 16 && one.stddev == 0, "single value");

    std::vector<double> hundred;
    for (int i = 100; i >= 1; --i) hundred.push_back(i);  // unsorted input
    SampleSummary s = summarize(hundred);
    check(s.count == 100 && s.min == 1 && s.max == 100, "min max on unsorted input");
    check(near(s.mean, 50.5), "mean");
    check(s.p50 == 50 && s.p95 == 95 && s.p99 == 99, "nearest-rank percentiles");
    check(near(s.stddev, std::sqrt((100.0 * 100.0 - 1.0) / 12.0)), "population stddev");

    SampleSummary spike = summarize({10, 10, 10, 10, 10, 10, 10, 10, 10, 200});
    check(spike.p50 == 10 && spike.p95 == 200 && spike.max == 200, "spike visible in p95/max");

    std::vector<double> sorted = {1, 2, 3, 4};
    check(percentileNearestRank(sorted, 0.0) == 1, "fraction 0 -> first");
    check(percentileNearestRank(sorted, 1.0) == 4, "fraction 1 -> last");
    check(percentileNearestRank(sorted, 0.5) == 2, "median of four is the lower middle");
    check(percentileNearestRank(sorted, 2.0) == 4 && percentileNearestRank(sorted, -1.0) == 1, "fraction clamped");
    check(percentileNearestRank({}, 0.5) == 0, "empty percentile");

    check(near(fpsFromFrameMs(16.0), 62.5), "fps from 16 ms");
    check(fpsFromFrameMs(0.0) == 0.0 && fpsFromFrameMs(-3.0) == 0.0, "fps guards zero and negative");

    std::printf("SampleStats: %d/%d checks passed\n", g_checks - g_failures, g_checks);
    return g_failures == 0 ? 0 : 1;
}
