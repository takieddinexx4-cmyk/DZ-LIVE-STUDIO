// SPDX-License-Identifier: GPL-2.0-or-later
#include "dz/preflight.hpp"

namespace dz::core {

bool PreflightReport::ready() const {
    if (checks.empty()) return false;
    for (const auto& c : checks) {
        if (c.state != CapabilityState::Available) return false;
    }
    return true;
}

namespace {
PreflightCheck check(const char* id, bool ok, const char* missingKey) {
    return PreflightCheck{id, ok ? CapabilityState::Available : CapabilityState::NeedsSetup,
                          ok ? "ready" : missingKey};
}
} // namespace

PreflightReport evaluatePathB(bool liveStudioInstalled, bool virtualCamera,
                              bool virtualAudio, bool resolutionMatch) {
    PreflightReport r;
    r.checks.push_back(check("live_studio_installed", liveStudioInstalled,
                             "live_studio_not_installed"));
    r.checks.push_back(check("virtual_camera", virtualCamera,
                             "virtual_camera_not_installed"));
    r.checks.push_back(check("virtual_audio", virtualAudio, "virtual_audio_not_ready"));
    r.checks.push_back(check("resolution_match", resolutionMatch, "resolution_mismatch"));
    return r;
}

PreflightReport evaluatePathC(bool hasUrl, bool hasKey, bool engineAvailable) {
    PreflightReport r;
    r.checks.push_back(check("rtmp_url", hasUrl, "needs_rtmp_url"));
    r.checks.push_back(check("stream_key", hasKey, "needs_stream_key"));
    r.checks.push_back(PreflightCheck{
        "engine",
        engineAvailable ? CapabilityState::Available : CapabilityState::Unavailable,
        engineAvailable ? "ready" : "engine_unavailable"});
    return r;
}

} // namespace dz::core
