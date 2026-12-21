#pragma once

#include <glm/glm.hpp>

#include "entity.h"
#include "physicsComponents.h"
#include "types.h"

namespace vax::physics {

struct RevoluteJoint final {
    const uint32_t parentBodyIndex;
    const uint32_t childBodyIndex;
    const bool isParentStatic;
    ecs::Entity entity;

    vax::vec3 parentAnchor = vax::vec3(0.0f);
    vax::vec3 childAnchor = vax::vec3(0.0f);
    vax::vec3 parentAxis = vax::vec3(0.0f, 1.0f, 0.0f);
    vax::vec3 childAxis = vax::vec3(0.0f, 1.0f, 0.0f);

    vax::real targetSpeed = 0.0f;
    vax::real maxTorque = 0.0f;

    static RevoluteJoint fromComponent(
        ecs::Entity entity,
        const ecs::RevoluteJointComponent& component,
        uint32_t parentBodyIndex,
        uint32_t childBodyIndex,
        bool isParentStatic
    ) noexcept {
        return RevoluteJoint{
            .parentBodyIndex = parentBodyIndex,
            .childBodyIndex = childBodyIndex,
            .isParentStatic = isParentStatic,
            .entity = entity,
            .parentAnchor = component.parentAnchor,
            .childAnchor = component.childAnchor,
            .parentAxis = component.parentAxis,
            .childAxis = component.childAxis,
            .targetSpeed = component.targetSpeed,
            .maxTorque = component.maxTorque
        };
    }
};

} // namespace vax::physics