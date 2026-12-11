// SPDX-License-Identifier: GPL-2.0-or-later
#include "dz/alerts.hpp"
#include <algorithm>

namespace dz::core {

bool AlertQueue::push(Alert alert, long long nowMs) {
    if (queue_.size() >= maxSize_) return false;
    auto it = lastAcceptedMs_.find(alert.type);
    if (it != lastAcceptedMs_.end() && cooldownMs_ > 0 &&
        nowMs - it->second < cooldownMs_)
        return false;
    lastAcceptedMs_[alert.type] = nowMs;
    if (alert.timestampMs == 0) alert.timestampMs = nowMs;
    queue_.push_back(std::move(alert));
    sequences_.push_back(sequence_++);
    return true;
}

std::optional<Alert> AlertQueue::popNext() {
    if (queue_.empty()) return std::nullopt;
    std::size_t best = 0;
    for (std::size_t i = 1; i < queue_.size(); ++i) {
        if (queue_[i].priority > queue_[best].priority ||
            (queue_[i].priority == queue_[best].priority &&
             sequences_[i] < sequences_[best]))
            best = i;
    }
    Alert result = queue_[best];
    queue_.erase(queue_.begin() + static_cast<std::ptrdiff_t>(best));
    sequences_.erase(sequences_.begin() + static_cast<std::ptrdiff_t>(best));
    return result;
}

void AlertQueue::clear() {
    queue_.clear();
    sequences_.clear();
    lastAcceptedMs_.clear();
}

} // namespace dz::core
