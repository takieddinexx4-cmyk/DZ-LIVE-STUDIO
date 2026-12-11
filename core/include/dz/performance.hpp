// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <cstddef>
#include <deque>
#include <optional>

namespace dz::core {

struct PerfSample {
    long long timestampMs = 0;
    double cpuPercent = 0.0;
    double ramUsedMb = 0.0;
    double ramTotalMb = 0.0;
    double fps = 0.0;
    long long droppedFrames = 0;
    int bitrateKbps = 0;
};

// Clamps every field into a sane range (never invents values beyond clamping).
PerfSample validateSample(PerfSample sample);

class PerfHistory {
public:
    explicit PerfHistory(std::size_t capacity = 120) : capacity_(capacity == 0 ? 1 : capacity) {}
    void push(PerfSample sample);
    double averageCpu() const;
    std::optional<PerfSample> latest() const;
    std::size_t size() const { return samples_.size(); }
    void clear() { samples_.clear(); }
private:
    std::size_t capacity_;
    std::deque<PerfSample> samples_;
};

} // namespace dz::core
