// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "dz/json.hpp"
#include <string>
#include <vector>

namespace dz::core {

struct WidgetManifest {
    std::string id;
    std::string nameKey;
    std::vector<std::string> requiredEvents;
    std::vector<std::string> settingsFields;
    std::string minAppVersion;
};

std::vector<WidgetManifest> builtinManifests();
JsonValue manifestToJson(const WidgetManifest& manifest);

} // namespace dz::core
