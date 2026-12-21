#pragma once

#include <glm/glm.hpp>
#include <nlohmann/json.hpp>

#include "jsonGlm.h"

namespace vax::physics {

struct RevoluteJointConfig final {
    glm::vec3 axis = glm::vec3(0.0f, 1.0f, 0.0f);
    float targetSpeed = 0.0f;
    float maxTorque = 0.0f;
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(RevoluteJointConfig, axis, targetSpeed, maxTorque)

} // namespace vax::physics
