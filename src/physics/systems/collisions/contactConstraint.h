#pragma once

#include <array>
#include <cstdint>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <span>

#include "shape.h"

namespace vax::physics {

struct ContactConstraint final {
    template <typename ShapeType> struct Body final {
        uint32_t index;
        Material material;
        glm::vec3 position;
        ShapeType shape;
    };

    struct PlaneShapeWrapper final {
        glm::quat orientation;
        physics::PlaneShape shape;
    };

    struct BoxShapeWrapper final {
        glm::quat orientation;
        glm::vec3 position;
        physics::BoxShape shape;
    };

    struct CylinderShapeWrapper final {
        glm::quat orientation;
        glm::vec3 position;
        physics::CylinderShape shape;
    };

    using SphereBody = Body<SphereShape>;
    using PlaneBody = Body<PlaneShapeWrapper>;
    using BoxBody = Body<BoxShapeWrapper>;
    using CylinderBody = Body<CylinderShapeWrapper>;

    struct BodyConstraint final {
        uint32_t index;
        glm::vec3 localPoint;
    };

    std::pair<BodyConstraint, BodyConstraint> bodies;
    uint32_t staticBodyIndex;

    glm::vec3 normalFromFirstToSecond;
    float penetrationDepth;

    float compliance = 0.0f;
    float staticFriction;
    float dynamicFriction;
    float restitution;

    float lambdaNormal = 0.0f;
    float lambdaTangent = 0.0f;

    float normalVelocityBefore = 0.0f;
};

struct ContactConstraintArray final {
    static constexpr uint32_t maxContacts = 8;

    std::array<ContactConstraint, maxContacts> contacts;
    uint32_t count = 0;

    std::span<const ContactConstraint> view() const noexcept { return {contacts.data(), count}; }
};

} // namespace vax::physics
