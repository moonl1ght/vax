#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <nlohmann/json.hpp>

#include "jsonGlm.h"
#include "transform.h"
#include "types.h"

namespace vax::scene {

struct PositionConfig final {
    glm::vec3 position = glm::vec3(0.0f);
    vax::vec4 rotation = vax::vec4(0.0f, 0.0f, 0.0f, 1.0f);

    math::Transform getTransform() const {
        return math::Transform(position, glm::quat(rotation.w, rotation.x, rotation.y, rotation.z), glm::vec3(1.0f));
    }
};

struct TransformConfig final {
    glm::vec3 position = glm::vec3(0.0f);
    glm::vec4 rotation = glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
    glm::vec3 scale = glm::vec3(1.0f);

    math::Transform getTransform() const {
        return math::Transform(position, glm::quat(rotation.w, rotation.x, rotation.y, rotation.z), scale);
    }
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(PositionConfig, position, rotation)

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(TransformConfig, position, rotation, scale)

} // namespace vax::scene
