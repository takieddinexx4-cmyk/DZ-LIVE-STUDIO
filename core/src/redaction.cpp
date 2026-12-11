// SPDX-License-Identifier: GPL-2.0-or-later
#include "dz/redaction.hpp"
#include <cctype>

namespace dz::core {
namespace {

std::string lowerOf(const std::string& s) {
    std::string out = s;
    for (char& c : out) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return out;
}
bool isKeyChar(char c) {
    return std::isalnum(static_cast<unsigned char>(c)) || c == '_' || c == '-';
}
bool isBlobChar(char c) {
    return std::isalnum(static_cast<unsigned char>(c)) || c == '+' || c == '/' ||
           c == '=' || c == '_' || c == '-';
}

// Pass 1: key<sep>value masking for known secret key names.
std::string maskKeyValues(const std::string& input) {
    static const char* keys[] = {"stream_key", "access_token", "refresh_token",
                                 "client_secret", "password", "secret", "token", "key"};
    std::string lower = lowerOf(input);
    std::string out;
    std::size_t i = 0;
    while (i < input.size()) {
        bool matched = false;
        // A key name must not be preceded by a key char (so "monkey" is safe),
        // but a quote before it is fine ("stream_key": "...").
        if (i == 0 || !isKeyChar(input[i - 1])) {
            for (const char* k : keys) {
                std::string key(k);
                if (lower.compare(i, key.size(), key) != 0) continue;
                std::size_t j = i + key.size();
                // Optional closing quote of a JSON key.
                if (j < input.size() && (input[j] == '"' || input[j] == '\'')) ++j;
                while (j < input.size() && (input[j] == ' ' || input[j] == '\t')) ++j;
                if (j >= input.size() || (input[j] != '=' && input[j] != ':')) continue;
                ++j;
                while (j < input.size() && (input[j] == ' ' || input[j] == '\t')) ++j;
                // Copy "key<sep>" verbatim, then mask the value.
                out.append(input, i, j - i);
                if (j < input.size() && (input[j] == '"' || input[j] == '\'')) {
                    char quote = input[j];
                    out.push_back(quote);
                    out += "****";
                    ++j;
                    while (j < input.size() && input[j] != quote) ++j;
                    if (j < input.size()) { out.push_back(quote); ++j; }
                } else {
                    out += "****";
                    while (j < input.size() &&
                           !std::isspace(static_cast<unsigned char>(input[j])) &&
                           input[j] != ',' && input[j] != ';' && input[j] != '&' &&
                           input[j] != '"' && input[j] != '\'' && input[j] != '}' &&
                           input[j] != ']')
                        ++j;
                }
                i = j;
                matched = true;
                break;
            }
        }
        if (!matched) out.push_back(input[i++]);
    }
    return out;
}

// Pass 2: Bearer tokens.
std::string maskBearer(const std::string& input) {
    std::string lower = lowerOf(input);
    std::string out;
    std::size_t i = 0;
    const std::string needle = "bearer ";
    while (i < input.size()) {
        if (lower.compare(i, needle.size(), needle) == 0 &&
            (i == 0 || !isKeyChar(input[i - 1]))) {
            out.append(input, i, needle.size());
            out += "****";
            i += needle.size();
            while (i < input.size() &&
                   !std::isspace(static_cast<unsigned char>(input[i])) &&
                   input[i] != '"' && input[i] != '\'' && input[i] != ',')
                ++i;
        } else {
            out.push_back(input[i++]);
        }
    }
    return out;
}

// Pass 3: RTMP URLs - keep scheme+host(+port), mask everything after the
// first path segment boundary beyond host, i.e. keep first segment (app)
// and mask the rest (the stream key segment).
std::string maskRtmp(const std::string& input) {
    std::string lower = lowerOf(input);
    std::string out;
    std::size_t i = 0;
    while (i < input.size()) {
        std::size_t schemeLen = 0;
        if (lower.compare(i, 8, "rtmps://") == 0) schemeLen = 8;
        else if (lower.compare(i, 7, "rtmp://") == 0) schemeLen = 7;
        if (schemeLen == 0) { out.push_back(input[i++]); continue; }
        std::size_t urlEnd = i;
        while (urlEnd < input.size() &&
               !std::isspace(static_cast<unsigned char>(input[urlEnd])) &&
               input[urlEnd] != '"' && input[urlEnd] != '\'' &&
               input[urlEnd] != '<' && input[urlEnd] != '>')
            ++urlEnd;
        std::size_t hostStart = i + schemeLen;
        std::size_t firstSlash = input.find('/', hostStart);
        if (firstSlash == std::string::npos || firstSlash >= urlEnd) {
            out.append(input, i, urlEnd - i);
            i = urlEnd;
            continue;
        }
        std::size_t secondSlash = input.find('/', firstSlash + 1);
        if (secondSlash == std::string::npos || secondSlash >= urlEnd) {
            // Only host/app - nothing key-like to mask.
            out.append(input, i, urlEnd - i);
            i = urlEnd;
            continue;
        }
        out.append(input, i, secondSlash + 1 - i);
        out += "****";
        i = urlEnd;
    }
    return out;
}

// Pass 4: long hex/base64-looking blobs (>= 32 chars) containing at least
// one digit and one letter (so plain long words survive).
std::string maskBlobs(const std::string& input) {
    std::string out;
    std::size_t i = 0;
    while (i < input.size()) {
        if (isBlobChar(input[i])) {
            std::size_t j = i;
            bool hasDigit = false, hasLetter = false;
            while (j < input.size() && isBlobChar(input[j])) {
                if (std::isdigit(static_cast<unsigned char>(input[j]))) hasDigit = true;
                if (std::isalpha(static_cast<unsigned char>(input[j]))) hasLetter = true;
                ++j;
            }
            if (j - i >= 32 && hasDigit && hasLetter) {
                out += "****";
            } else {
                out.append(input, i, j - i);
            }
            i = j;
        } else {
            out.push_back(input[i++]);
        }
    }
    return out;
}

} // namespace

std::string redactSecrets(const std::string& input) {
    return maskBlobs(maskRtmp(maskBearer(maskKeyValues(input))));
}

} // namespace dz::core
