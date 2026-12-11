// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <array>
#include <optional>
#include <string>

namespace dz::core {

enum class OutputPath { NativePartnerA, VirtualCameraB, ManualRtmpC, LocalD };
enum class PathState { Available, Unavailable, NeedsAction };

struct PathAssessment {
    OutputPath path = OutputPath::LocalD;
    PathState state = PathState::Unavailable;
    std::string reasonKey;
};

struct OutputInputs {
    bool partnerApproved = false;
    bool accountApprovedA = false;
    bool liveStudioInstalled = false;
    bool virtualCameraReady = false;
    bool virtualAudioReady = false;
    bool hasRtmpUrl = false;
    bool hasStreamKey = false;
    bool engineAvailable = false;
};

std::array<PathAssessment, 4> assessPaths(const OutputInputs& inputs);
std::optional<OutputPath> recommendPath(const std::array<PathAssessment, 4>& assessments);
std::string outputPathName(OutputPath path);

class OutputSelector {
public:
    // Only an Available path may be selected, and never while live.
    bool select(OutputPath path, const std::array<PathAssessment, 4>& assessments);
    void setLive(bool live) { live_ = live; }
    bool isLive() const { return live_; }
    std::optional<OutputPath> selected() const { return selected_; }
    void clear() { if (!live_) selected_.reset(); }
private:
    std::optional<OutputPath> selected_;
    bool live_ = false;
};

} // namespace dz::core
