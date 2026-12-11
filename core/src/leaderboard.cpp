// SPDX-License-Identifier: GPL-2.0-or-later
#include "dz/leaderboard.hpp"
#include <algorithm>

namespace dz::core {
namespace {
std::string keyOf(const LiveEvent& e) {
    if (!e.userId.empty()) return e.userId;
    return e.username;
}
void addTo(std::map<std::string, Leaderboard::Entry>& board, const LiveEvent& e,
           long long points) {
    std::string key = keyOf(e);
    if (key.empty() || points <= 0) return;
    auto& entry = board[key];
    entry.userId = e.userId;
    if (!e.username.empty()) entry.username = e.username;
    if (!e.displayName.empty()) entry.displayName = e.displayName;
    if (!e.avatarUrl.empty()) entry.avatarUrl = e.avatarUrl;
    entry.score += points;
}
std::vector<Leaderboard::Entry> top(const std::map<std::string, Leaderboard::Entry>& board,
                                    std::size_t n) {
    std::vector<Leaderboard::Entry> all;
    all.reserve(board.size());
    for (const auto& [k, v] : board) { (void)k; all.push_back(v); }
    std::sort(all.begin(), all.end(), [](const Leaderboard::Entry& a,
                                         const Leaderboard::Entry& b) {
        if (a.score != b.score) return a.score > b.score;
        return a.username < b.username;
    });
    if (all.size() > n) all.resize(n);
    return all;
}
} // namespace

void Leaderboard::addEvent(const LiveEvent& e) {
    if (e.isTest() && !includeTest_) return;
    if (e.type == EventType::Gift) {
        long long points = e.giftValue > 0 ? e.giftValue : e.giftCount;
        addTo(gifters_, e, points);
    } else if (e.type == EventType::Like) {
        long long points = e.likeCount > 0 ? e.likeCount : 1;
        addTo(likers_, e, points);
    }
}

std::vector<Leaderboard::Entry> Leaderboard::topGifters(std::size_t n) const {
    return top(gifters_, n);
}
std::vector<Leaderboard::Entry> Leaderboard::topLikers(std::size_t n) const {
    return top(likers_, n);
}
void Leaderboard::reset() {
    gifters_.clear();
    likers_.clear();
}

} // namespace dz::core
