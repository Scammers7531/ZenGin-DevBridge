#pragma once
// Portable descriptive statistics for benchmark samples (frame time, latency...).
// Nearest-rank percentiles; no interpolation, so the numbers are always observed values.

#include <cstddef>
#include <vector>

namespace devbridge::diagnostics {

struct SampleSummary {
    std::size_t count = 0;
    double min = 0, max = 0, mean = 0, stddev = 0, p50 = 0, p95 = 0, p99 = 0;
};

SampleSummary summarize(std::vector<double> values);
double percentileNearestRank(const std::vector<double>& sorted, double fraction);
double fpsFromFrameMs(double frameMs);  // 0 when frameMs <= 0

}  // namespace devbridge::diagnostics
