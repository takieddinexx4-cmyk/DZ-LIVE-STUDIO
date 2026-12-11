// SPDX-License-Identifier: GPL-2.0-or-later
#include "dz/rtmp.hpp"
#include <cctype>

namespace dz::core {

std::vector<std::string> validateRtmpUrl(const std::string& url) {
    std::vector<std::string> errors;
    if (url.empty()) { errors.push_back("empty_url"); return errors; }
    for (char c : url) {
        if (std::isspace(static_cast<unsigned char>(c))) {
            errors.push_back("contains_spaces");
            break;
        }
    }
    std::size_t schemeEnd = url.find("://");
    if (schemeEnd == std::string::npos) {
        errors.push_back("missing_scheme");
        return errors;
    }
    std::string scheme = url.substr(0, schemeEnd);
    for (char& c : scheme) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    if (scheme != "rtmp" && scheme != "rtmps") errors.push_back("invalid_scheme");
    std::string rest = url.substr(schemeEnd + 3);
    std::size_t slash = rest.find('/');
    std::string authority = slash == std::string::npos ? rest : rest.substr(0, slash);
    if (authority.empty()) errors.push_back("missing_host");
    if (authority.find('@') != std::string::npos)
        errors.push_back("embedded_credentials");
    // Host part (strip optional port).
    std::string host = authority;
    std::size_t colon = host.rfind(':');
    if (colon != std::string::npos) {
        std::string port = host.substr(colon + 1);
        host = host.substr(0, colon);
        bool portOk = !port.empty();
        for (char c : port) if (!std::isdigit(static_cast<unsigned char>(c))) portOk = false;
        if (!portOk) errors.push_back("invalid_port");
    }
    if (host.empty()) errors.push_back("missing_host");
    return errors;
}

bool isValidStreamKey(const std::string& key) {
    if (key.size() < 8 || key.size() > 256) return false;
    for (char c : key) {
        if (!(std::isalnum(static_cast<unsigned char>(c)) || c == '-' || c == '_' ||
              c == '.' || c == '~'))
            return false;
    }
    return true;
}

std::string maskStreamKey(const std::string& key) {
    return key.empty() ? std::string{} : std::string("****");
}

} // namespace dz::core
