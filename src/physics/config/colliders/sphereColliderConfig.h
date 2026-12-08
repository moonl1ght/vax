#pragma once

#include <nlohmann/json.hpp>

#include "physicsComponents.h"

namespace vax::physics {

struct SphereColliderConfig final {
    float radius = 1.0f;

    ecs::SphereColliderComponent getSphereColliderComponent() const {
        return {
            .radius = radius,
        };
    }
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(SphereColliderConfig, radius)

} // namespace vax::physics