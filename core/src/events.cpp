// SPDX-License-Identifier: GPL-2.0-or-later
#include "dz/events.hpp"

namespace dz::core {

std::string eventTypeName(EventType type) {
    switch (type) {
        case EventType::Comment: return "comment";
        case EventType::Gift: return "gift";
        case EventType::Like: return "like";
        case EventType::Follow: return "follow";
        case EventType::Share: return "share";
        case EventType::Join: return "join";
        case EventType::ViewerCount: return "viewer_count";
        case EventType::Subscribe: return "subscribe";
        case EventType::Unknown: return "unknown";
    }
    return "unknown";
}

EventType parseEventType(std::string_view name) {
    if (name == "comment") return EventType::Comment;
    if (name == "gift") return EventType::Gift;
    if (name == "like") return EventType::Like;
    if (name == "follow") return EventType::Follow;
    if (name == "share") return EventType::Share;
    if (name == "join") return EventType::Join;
    if (name == "viewer_count") return EventType::ViewerCount;
    if (name == "subscribe") return EventType::Subscribe;
    return EventType::Unknown;
}

std::string eventSourceName(EventSource source) {
    switch (source) {
        case EventSource::Official: return "official";
        case EventSource::Community: return "community";
        case EventSource::Test: return "test";
    }
    return "official";
}

EventSource parseEventSource(std::string_view name) {
    if (name == "community") return EventSource::Community;
    if (name == "test") return EventSource::Test;
    return EventSource::Official;
}

JsonValue toJson(const LiveEvent& e) {
    JsonValue v = JsonValue::object();
    v.set("type", eventTypeName(e.type));
    v.set("source", eventSourceName(e.source));
    v.set("id", e.id);
    v.set("userId", e.userId);
    v.set("username", e.username);
    v.set("displayName", e.displayName);
    v.set("avatarUrl", e.avatarUrl);
    v.set("text", e.text);
    v.set("giftName", e.giftName);
    v.set("giftCount", JsonValue(e.giftCount));
    v.set("giftValue", JsonValue(e.giftValue));
    v.set("likeCount", JsonValue(e.likeCount));
    v.set("viewerCount", JsonValue(e.viewerCount));
    v.set("timestampMs", JsonValue(e.timestampMs));
    return v;
}

namespace {
std::string strField(const JsonValue& v, const char* key) {
    const JsonValue* f = v.find(key);
    return f ? f->asString() : std::string{};
}
long long intField(const JsonValue& v, const char* key) {
    const JsonValue* f = v.find(key);
    return (f && f->isNumber()) ? f->asInt() : 0; // missing stays 0, never invented
}
} // namespace

LiveEvent eventFromJson(const JsonValue& v) {
    LiveEvent e;
    if (!v.isObject()) return e;
    e.type = parseEventType(strField(v, "type"));
    e.source = parseEventSource(strField(v, "source"));
    e.id = strField(v, "id");
    e.userId = strField(v, "userId");
    e.username = strField(v, "username");
    e.displayName = strField(v, "displayName");
    e.avatarUrl = strField(v, "avatarUrl");
    e.text = strField(v, "text");
    e.giftName = strField(v, "giftName");
    e.giftCount = intField(v, "giftCount");
    e.giftValue = intField(v, "giftValue");
    e.likeCount = intField(v, "likeCount");
    e.viewerCount = intField(v, "viewerCount");
    e.timestampMs = intField(v, "timestampMs");
    return e;
}

std::vector<std::string> validateEvent(const LiveEvent& e) {
    std::vector<std::string> errors;
    if (e.type == EventType::Unknown) errors.push_back("unknown_type");
    if (e.giftCount < 0) errors.push_back("negative_gift_count");
    if (e.giftValue < 0) errors.push_back("negative_gift_value");
    if (e.likeCount < 0) errors.push_back("negative_like_count");
    if (e.viewerCount < 0) errors.push_back("negative_viewer_count");
    if (e.timestampMs < 0) errors.push_back("negative_timestamp");
    if (e.type == EventType::Gift && e.giftName.empty() && e.giftCount == 0 && e.giftValue == 0)
        errors.push_back("gift_without_details");
    if (e.type == EventType::Comment && e.text.empty())
        errors.push_back("comment_without_text");
    return errors;
}

} // namespace dz::core
