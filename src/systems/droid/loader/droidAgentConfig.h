#pragma once

#include <unordered_map>

#include "colliderConfig.h"
#include "jointConfig.h"
#include "physicsBodyConfig.h"

namespace vax::droid {

struct DroidAgentConfig final {
    std::unordered_map<std::string, physics::PhysicsBodyConfig> _physicsBodies;
    std::unordered_map<std::string, physics::JointConfig> _physicsJoints;
    std::unordered_map<std::string, physics::ColliderConfig> _colliders;
};

} // namespace vax::droid