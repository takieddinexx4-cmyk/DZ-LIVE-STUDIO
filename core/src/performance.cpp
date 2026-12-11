// SPDX-License-Identifier: GPL-2.0-or-later
#include "dz/performance.hpp"
#include <algorithm>
#include <cmath>

namespace dz::core {

PerfSample validateSample(PerfSample s) {
    auto clampd = [](double v, double lo, double hi) {
        if (!std::isfinite(v)) return lo;
        return std::clamp(v, lo, hi);
    };
    if (s.timestampMs < 0) s.timestampMs = 0;
    s.cpuPercent = clampd(s.cpuPercent, 0.0, 100.0);
    s.ramTotalMb = clampd(s.ramTotalMb, 0.0, 1048576.0);
    s.ramUsedMb = clampd(s.ramUsedMb, 0.0, s.ramTotalMb > 0 ? s.ramTotalMb : 1048576.0);
    s.fps = clampd(s.fps, 0.0, 1000.0);
    if (s.droppedFrames < 0) s.droppedFrames = 0;
    s.bitrateKbps = std::clamp(s.bitrateKbps, 0, 200000);
    return s;
}

void PerfHistory::push(PerfSample sample) {
    samples_.push_back(validateSample(sample));
    while (samples_.size() > capacity_) samples_.pop_front();
}

double PerfHistory::averageCpu() const {
    if (samples_.empty()) return 0.0;
    double sum = 0.0;
    for (const auto& s : samples_) sum += s.cpuPercent;
    return sum / static_cast<double>(samples_.size());
}

std::optional<PerfSample> PerfHistory::latest() const {
    if (samples_.empty()) return std::nullopt;
    return samples_.back();
}

} // namespace dz::core
