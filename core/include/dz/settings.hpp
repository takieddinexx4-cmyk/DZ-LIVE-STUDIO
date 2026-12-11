// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "dz/json.hpp"
#include <string>
#include <vector>

namespace dz::core {

struct AppSettings {
    std::string language = "ar";
    std::string theme = "dark";
    bool performanceMode = false;
    double glassOpacity = 0.85;
    int canvasWidth = 1080;
    int canvasHeight = 1920;
    int fps = 30;
    int videoBitrateKbps = 4500;
    int audioBitrateKbps = 160;
    std::string encoder = "auto";
    std::string recordingPath;
    std::string recordingFormat = "mp4";
    std::string authBrokerUrl; // empty = not configured (no broker is hosted by default)
    bool communityProviderEnabled = false;
    bool overlayEnabled = true;
    long long alertCooldownMs = 3000;

    std::vector<std::string> validate() const;
};

JsonValue toJson(const AppSettings& settings);
// Unknown fields are ignored. Wrong-typed fields keep defaults; if errors is
// non-null, one entry per wrong-typed known field is appended.
AppSettings settingsFromJson(const JsonValue& value, std::vector<std::string>* errors = nullptr);

} // namespace dz::core
