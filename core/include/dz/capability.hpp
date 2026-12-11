// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once
#include <string>
#include <vector>

namespace dz::core {

enum class CapabilityState { Available, Unavailable, NeedsSetup, Unknown };

struct Capability {
    std::string id;
    CapabilityState state = CapabilityState::Unknown;
    std::string reasonKey;
};

std::vector<Capability> defaultCapabilities();
std::string capabilityStateName(CapabilityState state);

} // namespace dz::core
