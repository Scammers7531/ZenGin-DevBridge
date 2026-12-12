#include "diagnostics/SampleStats.hpp"

#include <algorithm>
#include <cmath>

namespace devbridge::diagnostics {

double percentileNearestRank(const std::vector<double>& sorted, double fraction) {
    if (sorted.empty()) return 0.0;
    fraction = std::min(1.0, std::max(0.0, fraction));
    const std::size_t rank = static_cast<std::size_t>(std::ceil(fraction * static_cast<double>(sorted.size())));
    const std::size_t index = rank == 0 ? 0 : rank - 1;
    return sorted[std::min(index, sorted.size() - 1)];
}

SampleSummary summarize(std::vector<double> values) {
    SampleSummary summary;
    summary.count = values.size();
    if (values.empty()) return summary;
    std::sort(values.begin(), values.end());
    summary.min = values.front();
    summary.max = values.back();
    double sum = 0.0;
    for (double v : values) sum += v;
    summary.mean = sum / static_cast<double>(values.size());
    double squares = 0.0;
    for (double v : values) squares += (v - summary.mean) * (v - summary.mean);
    summary.stddev = std::sqrt(squares / static_cast<double>(values.size()));
    summary.p50 = percentileNearestRank(values, 0.50);
    summary.p95 = percentileNearestRank(values, 0.95);
    summary.p99 = percentileNearestRank(values, 0.99);
    return summary;
}

double fpsFromFrameMs(double frameMs) { return frameMs > 0.0 ? 1000.0 / frameMs : 0.0; }

}  // namespace devbridge::diagnostics
