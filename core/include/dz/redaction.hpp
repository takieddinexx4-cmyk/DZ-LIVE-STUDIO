// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <string>

namespace dz::core {
// Masks secrets in free text: key=value / key: value / "key": "value" for
// key, token, secret, password, stream_key, access_token, refresh_token,
// client_secret (case-insensitive), Bearer tokens, RTMP URL key segments,
// and long hex/base64 blobs (>= 32 chars).
std::string redactSecrets(const std::string& input);
} // namespace dz::core
