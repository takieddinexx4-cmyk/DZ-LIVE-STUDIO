// SPDX-License-Identifier: GPL-2.0-or-later
#include "dz/capability.hpp"

namespace dz::core {

std::string capabilityStateName(CapabilityState state) {
    switch (state) {
        case CapabilityState::Available: return "available";
        case CapabilityState::Unavailable: return "unavailable";
        case CapabilityState::NeedsSetup: return "needs_setup";
        case CapabilityState::Unknown: return "unknown";
    }
    return "unknown";
}

std::vector<Capability> defaultCapabilities() {
    return {
        {"tiktok_login_qr", CapabilityState::NeedsSetup, "needs_auth_broker"},
        {"native_partner_output", CapabilityState::Unavailable, "awaiting_tiktok_approval"},
        {"virtual_camera", CapabilityState::Unknown, "not_checked"},
        {"virtual_audio", CapabilityState::Unknown, "not_checked"},
        {"manual_rtmp", CapabilityState::NeedsSetup, "needs_rtmp_url_and_stream_key"},
        {"recording", CapabilityState::Unknown, "engine_unavailable"},
        {"official_events", CapabilityState::Unavailable, "awaiting_tiktok_approval"},
        {"community_events", CapabilityState::Unavailable, "community_disabled"},
        {"moderation", CapabilityState::Unavailable, "awaiting_tiktok_approval"},
        {"overlay_server", CapabilityState::Available, "ready"},
    };
}

} // namespace dz::core
