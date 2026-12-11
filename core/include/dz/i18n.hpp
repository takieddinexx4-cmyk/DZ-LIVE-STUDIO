// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <string>
#include <string_view>
#include <vector>

namespace dz::core {

enum class Language { Arabic, English, French };

Language parseLanguage(std::string_view code); // "ar"/"en"/"fr", default Arabic
std::string languageCode(Language language);
bool isRtl(Language language);
// Falls back to English, then to the key itself.
std::string tr(Language language, std::string_view key);
std::vector<std::string> translationKeys();

} // namespace dz::core
