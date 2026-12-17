#pragma once

#include <glm/glm.hpp>
#include <nlohmann/json.hpp>

#include "jsonGlm.h"

namespace vax::physics {

struct WheelJointConfig final {
    glm::vec3 axis = glm::vec3(0.0f, 1.0f, 0.0f);
    glm::vec3 suspensionAxis = glm::vec3(0.0f, 1.0f, 0.0f);
    float stiffness = 0.0f;
    float damping = 0.0f;
    float minTravel = 0.0f;
    float maxTravel = 0.0f;
    float maxTorque = 0.0f;
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(
    WheelJointConfig, axis, suspensionAxis, stiffness, damping, minTravel, maxTravel, maxTorque
)

} // namespace vax::physics
