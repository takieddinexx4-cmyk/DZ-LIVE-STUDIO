// SPDX-License-Identifier: GPL-2.0-or-later
#include "dz/logging.hpp"
#include "dz/redaction.hpp"

namespace dz::core {

std::string logLevelName(LogLevel level) {
    switch (level) {
        case LogLevel::Debug: return "DEBUG";
        case LogLevel::Info: return "INFO";
        case LogLevel::Warning: return "WARN";
        case LogLevel::Error: return "ERROR";
    }
    return "INFO";
}

void Logger::log(LogLevel level, const std::string& message) {
    std::string line = "[" + logLevelName(level) + "] " + redactSecrets(message);
    std::lock_guard<std::mutex> lock(mutex_);
    if (static_cast<int>(level) < static_cast<int>(minLevel_)) return;
    entries_.push_back(std::move(line));
    while (entries_.size() > maxEntries_) entries_.pop_front();
}

std::vector<std::string> Logger::entries() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return std::vector<std::string>(entries_.begin(), entries_.end());
}

void Logger::setMinLevel(LogLevel level) {
    std::lock_guard<std::mutex> lock(mutex_);
    minLevel_ = level;
}
LogLevel Logger::minLevel() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return minLevel_;
}
std::size_t Logger::size() const {
    std::lock_guard<std::mutex> lock(mutex_);
    return entries_.size();
}
void Logger::clear() {
    std::lock_guard<std::mutex> lock(mutex_);
    entries_.clear();
}

} // namespace dz::core
