#pragma once

#include <nlohmann/json.hpp>

#include "physicsComponents.h"

namespace vax::physics {

struct PlaneColliderConfig final {
    float normalX = 0.0f;
    float normalY = 0.0f;
    float normalZ = 0.0f;
    float distance = 0.0f;

    ecs::PlaneColliderComponent getPlaneColliderComponent() const {
        return {
            .normal = glm::vec3(normalX, normalY, normalZ),
            .distance = distance,
        };
    }
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(PlaneColliderConfig, normalX, normalY, normalZ, distance)

} // namespace vax::physics