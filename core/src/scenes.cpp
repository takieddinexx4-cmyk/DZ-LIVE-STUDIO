// SPDX-License-Identifier: GPL-2.0-or-later
#include "dz/scenes.hpp"
#include <algorithm>

namespace dz::core {

std::string sourceKindName(SourceKind kind) {
    switch (kind) {
        case SourceKind::DisplayCapture: return "display_capture";
        case SourceKind::WindowCapture: return "window_capture";
        case SourceKind::GameCapture: return "game_capture";
        case SourceKind::Webcam: return "webcam";
        case SourceKind::Image: return "image";
        case SourceKind::Media: return "media";
        case SourceKind::Text: return "text";
        case SourceKind::Color: return "color";
        case SourceKind::AudioInput: return "audio_input";
        case SourceKind::AudioOutput: return "audio_output";
        case SourceKind::BrowserSource: return "browser_source";
    }
    return "color";
}

SourceKind parseSourceKind(std::string_view name) {
    if (name == "display_capture") return SourceKind::DisplayCapture;
    if (name == "window_capture") return SourceKind::WindowCapture;
    if (name == "game_capture") return SourceKind::GameCapture;
    if (name == "webcam") return SourceKind::Webcam;
    if (name == "image") return SourceKind::Image;
    if (name == "media") return SourceKind::Media;
    if (name == "text") return SourceKind::Text;
    if (name == "audio_input") return SourceKind::AudioInput;
    if (name == "audio_output") return SourceKind::AudioOutput;
    if (name == "browser_source") return SourceKind::BrowserSource;
    return SourceKind::Color;
}

bool SceneCollection::addScene(Scene scene) {
    if (scene.id.empty() || findScene(scene.id)) return false;
    std::string id = scene.id;
    scenes.push_back(std::move(scene));
    if (activeSceneId.empty()) activeSceneId = id;
    return true;
}

bool SceneCollection::removeScene(std::string_view sceneId) {
    auto it = std::find_if(scenes.begin(), scenes.end(),
                           [&](const Scene& s) { return s.id == sceneId; });
    if (it == scenes.end()) return false;
    scenes.erase(it);
    if (activeSceneId == sceneId)
        activeSceneId = scenes.empty() ? std::string{} : scenes.front().id;
    return true;
}

bool SceneCollection::renameScene(std::string_view sceneId, std::string newName) {
    Scene* s = findScene(sceneId);
    if (!s || newName.empty()) return false;
    s->name = std::move(newName);
    return true;
}

Scene* SceneCollection::findScene(std::string_view sceneId) {
    for (auto& s : scenes) if (s.id == sceneId) return &s;
    return nullptr;
}
const Scene* SceneCollection::findScene(std::string_view sceneId) const {
    for (const auto& s : scenes) if (s.id == sceneId) return &s;
    return nullptr;
}

bool SceneCollection::setActiveScene(std::string_view sceneId) {
    if (!findScene(sceneId)) return false;
    activeSceneId = std::string(sceneId);
    return true;
}

bool SceneCollection::addSource(std::string_view sceneId, SceneSource source) {
    Scene* s = findScene(sceneId);
    if (!s || source.id.empty()) return false;
    for (const auto& existing : s->sources) if (existing.id == source.id) return false;
    s->sources.push_back(std::move(source));
    return true;
}

bool SceneCollection::removeSource(std::string_view sceneId, std::string_view sourceId) {
    Scene* s = findScene(sceneId);
    if (!s) return false;
    auto it = std::find_if(s->sources.begin(), s->sources.end(),
                           [&](const SceneSource& x) { return x.id == sourceId; });
    if (it == s->sources.end()) return false;
    s->sources.erase(it);
    return true;
}

bool SceneCollection::moveSource(std::string_view sceneId, std::string_view sourceId,
                                 std::size_t newIndex) {
    Scene* s = findScene(sceneId);
    if (!s) return false;
    auto it = std::find_if(s->sources.begin(), s->sources.end(),
                           [&](const SceneSource& x) { return x.id == sourceId; });
    if (it == s->sources.end()) return false;
    SceneSource moved = std::move(*it);
    s->sources.erase(it);
    std::size_t idx = std::min(newIndex, s->sources.size());
    s->sources.insert(s->sources.begin() + static_cast<std::ptrdiff_t>(idx), std::move(moved));
    return true;
}

JsonValue toJson(const SceneSource& s) {
    JsonValue v = JsonValue::object();
    v.set("id", s.id);
    v.set("name", s.name);
    v.set("kind", sourceKindName(s.kind));
    v.set("visible", JsonValue(s.visible));
    v.set("locked", JsonValue(s.locked));
    v.set("x", JsonValue(s.x));
    v.set("y", JsonValue(s.y));
    v.set("width", JsonValue(s.width));
    v.set("height", JsonValue(s.height));
    v.set("rotation", JsonValue(s.rotation));
    v.set("opacity", JsonValue(s.opacity));
    v.set("settings", s.settings);
    return v;
}

JsonValue toJson(const Scene& scene) {
    JsonValue v = JsonValue::object();
    v.set("id", scene.id);
    v.set("name", scene.name);
    JsonValue arr = JsonValue::array();
    for (const auto& s : scene.sources) arr.push(toJson(s));
    v.set("sources", std::move(arr));
    return v;
}

JsonValue toJson(const SceneCollection& c) {
    JsonValue v = JsonValue::object();
    JsonValue arr = JsonValue::array();
    for (const auto& s : c.scenes) arr.push(toJson(s));
    v.set("scenes", std::move(arr));
    v.set("activeSceneId", c.activeSceneId);
    return v;
}

namespace {
std::string strF(const JsonValue& v, const char* k, const std::string& d = {}) {
    const JsonValue* f = v.find(k);
    return (f && f->isString()) ? f->asString() : d;
}
double numF(const JsonValue& v, const char* k, double d) {
    const JsonValue* f = v.find(k);
    return (f && f->isNumber()) ? f->asNumber() : d;
}
bool boolF(const JsonValue& v, const char* k, bool d) {
    const JsonValue* f = v.find(k);
    return (f && f->isBool()) ? f->asBool() : d;
}
} // namespace

SceneSource sceneSourceFromJson(const JsonValue& v) {
    SceneSource s;
    if (!v.isObject()) return s;
    s.id = strF(v, "id");
    s.name = strF(v, "name");
    s.kind = parseSourceKind(strF(v, "kind", "color"));
    s.visible = boolF(v, "visible", true);
    s.locked = boolF(v, "locked", false);
    s.x = numF(v, "x", 0.0);
    s.y = numF(v, "y", 0.0);
    s.width = numF(v, "width", 0.0);
    s.height = numF(v, "height", 0.0);
    s.rotation = numF(v, "rotation", 0.0);
    s.opacity = numF(v, "opacity", 1.0);
    if (const JsonValue* f = v.find("settings")) s.settings = *f;
    return s;
}

Scene sceneFromJson(const JsonValue& v) {
    Scene scene;
    if (!v.isObject()) return scene;
    scene.id = strF(v, "id");
    scene.name = strF(v, "name");
    if (const JsonValue* f = v.find("sources"); f && f->isArray()) {
        for (const auto& item : f->asArray()) scene.sources.push_back(sceneSourceFromJson(item));
    }
    return scene;
}

SceneCollection sceneCollectionFromJson(const JsonValue& v) {
    SceneCollection c;
    if (!v.isObject()) return c;
    if (const JsonValue* f = v.find("scenes"); f && f->isArray()) {
        for (const auto& item : f->asArray()) c.scenes.push_back(sceneFromJson(item));
    }
    c.activeSceneId = strF(v, "activeSceneId");
    if (!c.activeSceneId.empty() && !c.findScene(c.activeSceneId))
        c.activeSceneId = c.scenes.empty() ? std::string{} : c.scenes.front().id;
    return c;
}

} // namespace dz::core
