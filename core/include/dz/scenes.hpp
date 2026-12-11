// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "dz/json.hpp"
#include <string>
#include <string_view>
#include <vector>

namespace dz::core {

enum class SourceKind {
    DisplayCapture, WindowCapture, GameCapture, Webcam, Image, Media,
    Text, Color, AudioInput, AudioOutput, BrowserSource
};

struct SceneSource {
    std::string id;
    std::string name;
    SourceKind kind = SourceKind::Color;
    bool visible = true;
    bool locked = false;
    double x = 0.0;
    double y = 0.0;
    double width = 0.0;
    double height = 0.0;
    double rotation = 0.0;
    double opacity = 1.0;
    JsonValue settings = JsonValue::object();
};

struct Scene {
    std::string id;
    std::string name;
    std::vector<SceneSource> sources;
};

struct SceneCollection {
    std::vector<Scene> scenes;
    std::string activeSceneId;

    bool addScene(Scene scene);
    bool removeScene(std::string_view sceneId);
    bool renameScene(std::string_view sceneId, std::string newName);
    Scene* findScene(std::string_view sceneId);
    const Scene* findScene(std::string_view sceneId) const;
    bool setActiveScene(std::string_view sceneId);
    bool addSource(std::string_view sceneId, SceneSource source);
    bool removeSource(std::string_view sceneId, std::string_view sourceId);
    // Move source to newIndex (clamped). Returns false if not found.
    bool moveSource(std::string_view sceneId, std::string_view sourceId, std::size_t newIndex);
};

std::string sourceKindName(SourceKind kind);
SourceKind parseSourceKind(std::string_view name);
JsonValue toJson(const SceneSource& source);
JsonValue toJson(const Scene& scene);
JsonValue toJson(const SceneCollection& collection);
SceneSource sceneSourceFromJson(const JsonValue& value);
Scene sceneFromJson(const JsonValue& value);
SceneCollection sceneCollectionFromJson(const JsonValue& value);

} // namespace dz::core
