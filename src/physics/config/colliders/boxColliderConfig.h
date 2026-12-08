#pragma once

#include <nlohmann/json.hpp>

#include "physicsComponents.h"

namespace vax::physics {

struct BoxColliderConfig final {
    float sizeX = 1.0f;
    float sizeY = 1.0f;
    float sizeZ = 1.0f;

    ecs::BoxColliderComponent getBoxColliderComponent() const {
        return {
            .size = glm::vec3(sizeX, sizeY, sizeZ),
        };
    }
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(BoxColliderConfig, sizeX, sizeY, sizeZ)

} // namespace vax::physics