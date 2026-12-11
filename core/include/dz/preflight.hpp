// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include "dz/capability.hpp"
#include <string>
#include <vector>

namespace dz::core {

struct PreflightCheck {
    std::string id;
    CapabilityState state = CapabilityState::Unknown;
    std::string detailKey;
};

struct PreflightReport {
    std::vector<PreflightCheck> checks;
    bool ready() const;
};

PreflightReport evaluatePathB(bool liveStudioInstalled, bool virtualCamera,
                              bool virtualAudio, bool resolutionMatch);
PreflightReport evaluatePathC(bool hasUrl, bool hasKey, bool engineAvailable);

} // namespace dz::core
