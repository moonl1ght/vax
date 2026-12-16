#pragma once

#include <nlohmann/json.hpp>

#include "physicsComponents.h"

namespace vax::physics {

struct PhysicsBodyConfig final {

    float invMass = 0.0f;
    float restitution = 0.0f;
    float staticFriction = 0.0f;
    float dynamicFriction = 0.3f;
    float linearDamping = 0.0f;
    float angularDamping = 0.0f;
    bool isStatic = false;

    ecs::RigidBodyComponent getRigidBodyComponent() const {
        return {
            .invMass = invMass,
            .restitution = restitution,
            .staticFriction = staticFriction,
            .dynamicFriction = dynamicFriction,
            .linearDamping = linearDamping,
            .angularDamping = angularDamping,
        };
    }

    ecs::StaticRigidBodyComponent getStaticRigidBodyComponent() const {
        return {
            .restitution = restitution,
            .staticFriction = staticFriction,
            .dynamicFriction = dynamicFriction,
        };
    }
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(
    PhysicsBodyConfig, invMass, restitution, staticFriction, dynamicFriction, linearDamping, angularDamping, isStatic
)

} // namespace vax::physics
