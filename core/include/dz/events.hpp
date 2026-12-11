// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "dz/json.hpp"
#include <string>
#include <string_view>
#include <vector>

namespace dz::core {

enum class EventType { Comment, Gift, Like, Follow, Share, Join, ViewerCount, Subscribe, Unknown };
enum class EventSource { Official, Community, Test };

struct LiveEvent {
    EventType type = EventType::Unknown;
    EventSource source = EventSource::Official;
    std::string id;
    std::string userId;
    std::string username;
    std::string displayName;
    std::string avatarUrl;
    std::string text;
    std::string giftName;
    long long giftCount = 0;
    long long giftValue = 0;
    long long likeCount = 0;
    long long viewerCount = 0;
    long long timestampMs = 0;
    bool isTest() const { return source == EventSource::Test; }
};

std::string eventTypeName(EventType type);
EventType parseEventType(std::string_view name);
std::string eventSourceName(EventSource source);
EventSource parseEventSource(std::string_view name);
JsonValue toJson(const LiveEvent& event);
LiveEvent eventFromJson(const JsonValue& value);
std::vector<std::string> validateEvent(const LiveEvent& event);

} // namespace dz::core
