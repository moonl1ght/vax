#pragma once

#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <nlohmann/json.hpp>

#include "jsonGlm.h"
#include "transform.h"

namespace vax::scene {

struct TransformConfig final {
    glm::vec3 position = glm::vec3(0.0f);
    glm::vec4 rotation = glm::vec4(0.0f, 0.0f, 0.0f, 1.0f);
    glm::vec3 scale = glm::vec3(1.0f);

    math::Transform getTransform() const {
        math::Transform transform;
        transform.position = position;
        transform.orientation = glm::normalize(glm::quat(rotation.w, rotation.x, rotation.y, rotation.z));
        transform.scale = scale;
        return transform;
    }
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(TransformConfig, position, rotation, scale)

} // namespace vax::scene
