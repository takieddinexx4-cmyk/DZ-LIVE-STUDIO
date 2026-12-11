// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "dz/events.hpp"
#include <cstddef>
#include <map>
#include <optional>
#include <string>
#include <vector>

namespace dz::core {

struct Alert {
    std::string id;
    EventType type = EventType::Unknown;
    std::string title;
    std::string body;
    int priority = 0;
    long long timestampMs = 0;
};

class AlertQueue {
public:
    explicit AlertQueue(std::size_t maxSize = 50, long long cooldownMs = 3000)
        : maxSize_(maxSize), cooldownMs_(cooldownMs) {}
    // False if within per-type cooldown of last accepted alert, or queue full.
    bool push(Alert alert, long long nowMs);
    std::optional<Alert> popNext(); // highest priority, then FIFO
    std::size_t size() const { return queue_.size(); }
    bool empty() const { return queue_.empty(); }
    void clear();
    void setCooldownMs(long long ms) { cooldownMs_ = ms < 0 ? 0 : ms; }
    long long cooldownMs() const { return cooldownMs_; }
    void setMaxSize(std::size_t n) { maxSize_ = n; }
private:
    std::vector<Alert> queue_;
    std::map<EventType, long long> lastAcceptedMs_;
    std::size_t maxSize_;
    long long cooldownMs_;
    unsigned long long sequence_ = 0;
    std::vector<unsigned long long> sequences_;
};

} // namespace dz::core
