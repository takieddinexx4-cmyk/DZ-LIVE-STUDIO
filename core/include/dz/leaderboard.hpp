// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "dz/events.hpp"
#include <cstddef>
#include <map>
#include <string>
#include <vector>

namespace dz::core {

class Leaderboard {
public:
    struct Entry {
        std::string userId;
        std::string username;
        std::string displayName;
        std::string avatarUrl;
        long long score = 0;
    };
    // Test events are excluded by default so simulated data never pollutes
    // real boards.
    explicit Leaderboard(bool includeTest = false) : includeTest_(includeTest) {}
    void addEvent(const LiveEvent& event);
    std::vector<Entry> topGifters(std::size_t n) const;
    std::vector<Entry> topLikers(std::size_t n) const;
    void reset();
    bool includeTest() const { return includeTest_; }
private:
    bool includeTest_;
    std::map<std::string, Entry> gifters_;
    std::map<std::string, Entry> likers_;
};

} // namespace dz::core
