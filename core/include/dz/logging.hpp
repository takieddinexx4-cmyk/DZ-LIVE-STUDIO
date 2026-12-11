// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <cstddef>
#include <deque>
#include <mutex>
#include <string>
#include <vector>

namespace dz::core {

enum class LogLevel { Debug, Info, Warning, Error };
std::string logLevelName(LogLevel level);

class Logger {
public:
    explicit Logger(std::size_t maxEntries = 500) : maxEntries_(maxEntries == 0 ? 1 : maxEntries) {}
    void log(LogLevel level, const std::string& message);
    void debug(const std::string& m) { log(LogLevel::Debug, m); }
    void info(const std::string& m) { log(LogLevel::Info, m); }
    void warning(const std::string& m) { log(LogLevel::Warning, m); }
    void error(const std::string& m) { log(LogLevel::Error, m); }
    std::vector<std::string> entries() const;
    void setMinLevel(LogLevel level);
    LogLevel minLevel() const;
    std::size_t size() const;
    void clear();
private:
    std::size_t maxEntries_;
    LogLevel minLevel_ = LogLevel::Debug;
    std::deque<std::string> entries_;
    mutable std::mutex mutex_;
};

} // namespace dz::core
