#pragma once

#include <entity.h>

#include "components.h"

namespace vax::physics {

struct StaticBody final {
    glm::vec3 position;
    glm::quat orientation;

    ecs::Entity entity;

    static StaticBody fromTransform(ecs::Entity entity, const ecs::TransformComponent& transformComponent) noexcept {
        return StaticBody{
            .position = transformComponent.transform.getPosition(),
            .orientation = transformComponent.transform.getOrientation(),
            .entity = entity,
        };
    }
};

struct DynamicBody final {
    glm::vec3 position;
    glm::vec3 previousPosition;
    glm::vec3 predictedPosition = glm::vec3(0.0f);
    glm::vec3 velocity;
    glm::quat orientation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
    glm::quat previousOrientation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
    glm::quat predictedOrientation = glm::quat(1.0f, 0.0f, 0.0f, 0.0f);
    glm::vec3 angularVelocity = glm::vec3(0.0f);
    glm::vec3 invInertiaLocal = glm::vec3(0.0f);

    const float invMass = 0.0f;
    const float linearDamping = 0.0f;
    const float angularDamping = 0.0f;
    const float gravityScale = 1.0f;
    float restTimer = 0.0f;

    ecs::Entity entity;

    static DynamicBody fromTransformAndRigidBody(
        ecs::Entity entity, const ecs::TransformComponent& transformComponent, const ecs::RigidBodyComponent& rigidBody
    ) noexcept {
        return DynamicBody{
            .position = transformComponent.transform.getPosition(),
            .previousPosition = transformComponent.transform.getPosition(),
            .velocity = glm::vec3(0.0f),
            .orientation = transformComponent.transform.getOrientation(),
            .invMass = rigidBody.invMass,
            .linearDamping = rigidBody.linearDamping,
            .angularDamping = rigidBody.angularDamping,
            .gravityScale = rigidBody.gravityScale,
            .entity = entity,
        };
    }
};

} // namespace vax::physics
