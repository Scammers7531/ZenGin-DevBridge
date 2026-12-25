#include "navigation/Follow.hpp"

#include <algorithm>

namespace devbridge::navigation {

const char* toString(FollowAction action) {
    switch (action) {
        case FollowAction::Hold: return "hold";
        case FollowAction::Walk: return "walk";
        case FollowAction::Lost: return "lost";
    }
    return "unknown";
}

FollowAction FollowController::decide(std::uint64_t nowMs, bool targetPresent, double distance) {
    const std::uint64_t elapsed = started_ && nowMs >= lastMs_ ? nowMs - lastMs_ : 0;
    if (started_) (walking_ ? walkMs_ : holdMs_) += elapsed;
    if (started_ && lastDistance_ >= 0.0 && lastDistance_ <= config_.maxDistance) inBandMs_ += elapsed;
    started_ = true;
    lastMs_ = nowMs;
    lastDistance_ = targetPresent ? distance : -1.0;
    if (!targetPresent) {
        if (!missing_) { missing_ = true; missingSinceMs_ = nowMs; }
        if (nowMs - missingSinceMs_ >= config_.lostAfterMs) return FollowAction::Lost;
        return walking_ ? FollowAction::Walk : FollowAction::Hold;  // keep the previous behaviour briefly
    }
    missing_ = false;
    maxDistance_ = std::max(maxDistance_, distance);
    const bool wasWalking = walking_;
    if (walking_ && distance <= config_.minDistance) walking_ = false;
    else if (!walking_ && distance > config_.maxDistance) walking_ = true;
    if (walking_ != wasWalking) ++transitions_;
    return walking_ ? FollowAction::Walk : FollowAction::Hold;
}

EscortReport analyzeEscort(const std::vector<EscortSample>& samples, const EscortConfig& config) {
    EscortReport report;
    report.sampleCount = samples.size();
    if (samples.size() < 2) { report.verdict = "insufficient_samples"; return report; }
    double sum = 0.0;
    int present = 0;
    std::uint64_t farRun = 0;
    for (std::size_t i = 0; i < samples.size(); ++i) {
        const EscortSample& sample = samples[i];
        const std::uint64_t dt = i == 0 ? 0 : sample.elapsedMs - std::min(sample.elapsedMs, samples[i - 1].elapsedMs);
        if (!sample.npcPresent) {
            ++report.missingSamples;
            farRun = 0;
            continue;
        }
        ++present;
        sum += sample.distance;
        report.maxDistance = std::max(report.maxDistance, sample.distance);
        if (sample.distance > config.closeDistance) report.timeBeyondCloseMs += dt;
        if (sample.distance > config.leftBehindDistance) {
            farRun += dt;
            report.longestBeyondLeftBehindMs = std::max(report.longestBeyondLeftBehindMs, farRun);
        } else {
            farRun = 0;
        }
    }
    report.meanDistance = present > 0 ? sum / present : 0.0;
    if (present == 0) report.verdict = "npc_missing";
    else if (report.longestBeyondLeftBehindMs >= config.leftBehindMs) report.verdict = "left_behind";
    else if (report.timeBeyondCloseMs > 0) report.verdict = "lagged";
    else report.verdict = "stayed_close";
    return report;
}

}  // namespace devbridge::navigation
