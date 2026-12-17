#pragma once

#include <nlohmann/json.hpp>

#include "physicsComponents.h"

namespace vax::physics {

struct CylinderColliderConfig final {
    float radius = 0.5f;
    float height = 1.0f;

    ecs::CylinderColliderComponent getCylinderColliderComponent() const {
        return {
            .radius = radius,
            .height = height,
        };
    }
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(CylinderColliderConfig, radius, height)

} // namespace vax::physics
