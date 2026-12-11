// SPDX-License-Identifier: GPL-2.0-or-later
#include "dz/output_paths.hpp"

namespace dz::core {

std::string outputPathName(OutputPath path) {
    switch (path) {
        case OutputPath::NativePartnerA: return "native_partner_a";
        case OutputPath::VirtualCameraB: return "virtual_camera_b";
        case OutputPath::ManualRtmpC: return "manual_rtmp_c";
        case OutputPath::LocalD: return "local_d";
    }
    return "local_d";
}

std::array<PathAssessment, 4> assessPaths(const OutputInputs& in) {
    std::array<PathAssessment, 4> out;
    // A: native partner output only with both TikTok approvals.
    out[0].path = OutputPath::NativePartnerA;
    if (in.partnerApproved && in.accountApprovedA) {
        out[0].state = PathState::Available;
        out[0].reasonKey = "ready";
    } else {
        out[0].state = PathState::Unavailable;
        out[0].reasonKey = "awaiting_tiktok_approval";
    }
    // B: virtual camera into TikTok LIVE Studio.
    out[1].path = OutputPath::VirtualCameraB;
    if (in.liveStudioInstalled && in.virtualCameraReady && in.virtualAudioReady) {
        out[1].state = PathState::Available;
        out[1].reasonKey = "ready";
    } else {
        out[1].state = PathState::NeedsAction;
        std::string missing;
        auto add = [&](const char* key) {
            if (!missing.empty()) missing += ",";
            missing += key;
        };
        if (!in.liveStudioInstalled) add("live_studio_not_installed");
        if (!in.virtualCameraReady) add("virtual_camera_not_installed");
        if (!in.virtualAudioReady) add("virtual_audio_not_ready");
        out[1].reasonKey = missing;
    }
    // C: manual RTMP needs both URL and stream key.
    out[2].path = OutputPath::ManualRtmpC;
    if (in.hasRtmpUrl && in.hasStreamKey) {
        out[2].state = PathState::Available;
        out[2].reasonKey = "ready";
    } else {
        out[2].state = PathState::NeedsAction;
        if (!in.hasRtmpUrl && !in.hasStreamKey) out[2].reasonKey = "needs_rtmp_url_and_stream_key";
        else if (!in.hasRtmpUrl) out[2].reasonKey = "needs_rtmp_url";
        else out[2].reasonKey = "needs_stream_key";
    }
    // D: local recording/preview needs the engine.
    out[3].path = OutputPath::LocalD;
    if (in.engineAvailable) {
        out[3].state = PathState::Available;
        out[3].reasonKey = "ready";
    } else {
        out[3].state = PathState::Unavailable;
        out[3].reasonKey = "engine_unavailable";
    }
    return out;
}

std::optional<OutputPath> recommendPath(const std::array<PathAssessment, 4>& assessments) {
    // assessments are in A,B,C,D order by construction; still match by path
    // so a shuffled array recommends correctly.
    const OutputPath order[4] = {OutputPath::NativePartnerA, OutputPath::VirtualCameraB,
                                 OutputPath::ManualRtmpC, OutputPath::LocalD};
    for (OutputPath wanted : order) {
        for (const auto& a : assessments) {
            if (a.path == wanted && a.state == PathState::Available) return wanted;
        }
    }
    return std::nullopt;
}

bool OutputSelector::select(OutputPath path, const std::array<PathAssessment, 4>& assessments) {
    if (live_) return false;
    for (const auto& a : assessments) {
        if (a.path == path) {
            if (a.state != PathState::Available) return false;
            selected_ = path;
            return true;
        }
    }
    return false;
}

} // namespace dz::core
