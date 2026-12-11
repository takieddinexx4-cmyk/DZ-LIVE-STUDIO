// SPDX-License-Identifier: GPL-2.0-or-later
#include "dz/overlay.hpp"

namespace dz::core {

std::vector<WidgetManifest> builtinManifests() {
    const std::string v = "0.1.0";
    return {
        {"recent-follower", "widget_recent_follower", {"follow"}, {"theme", "duration_ms"}, v},
        {"recent-gift", "widget_recent_gift", {"gift"}, {"theme", "duration_ms"}, v},
        {"top-gifters", "widget_top_gifters", {"gift"}, {"theme", "count"}, v},
        {"top-likers", "widget_top_likers", {"like"}, {"theme", "count"}, v},
        {"gift-goal", "widget_gift_goal", {"gift"}, {"theme", "goal"}, v},
        {"chat-box", "widget_chat_box", {"comment"}, {"theme", "max_messages"}, v},
        {"countdown", "widget_countdown", {}, {"theme", "minutes", "label"}, v},
        {"social-links", "widget_social_links", {}, {"theme", "links"}, v},
        {"viewer-count", "widget_viewer_count", {"viewer_count"}, {"theme"}, v},
        {"event-feed", "widget_event_feed",
         {"comment", "gift", "like", "follow", "share", "join", "subscribe"},
         {"theme", "max_items"}, v},
    };
}

JsonValue manifestToJson(const WidgetManifest& m) {
    JsonValue v = JsonValue::object();
    v.set("id", m.id);
    v.set("nameKey", m.nameKey);
    JsonValue events = JsonValue::array();
    for (const auto& e : m.requiredEvents) events.push(JsonValue(e));
    v.set("requiredEvents", std::move(events));
    JsonValue fields = JsonValue::array();
    for (const auto& f : m.settingsFields) fields.push(JsonValue(f));
    v.set("settingsFields", std::move(fields));
    v.set("minAppVersion", m.minAppVersion);
    return v;
}

} // namespace dz::core
