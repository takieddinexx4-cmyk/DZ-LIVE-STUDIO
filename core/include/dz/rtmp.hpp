// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <string>
#include <vector>

namespace dz::core {
// Error keys, empty = valid. Never echoes the URL/key back.
std::vector<std::string> validateRtmpUrl(const std::string& url);
bool isValidStreamKey(const std::string& key);
std::string maskStreamKey(const std::string& key); // always "****" for non-empty
} // namespace dz::core
