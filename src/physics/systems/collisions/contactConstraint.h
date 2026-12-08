#pragma once

#include <algorithm>
#include <cstdint>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <optional>

#include "shape.h"

namespace vax::physics {

struct ContactConstraint final {
    enum class StaticBodyIndex : uint32_t {
        First = 0,
        Second = 1,
        None = 2,
    };

    template <typename ShapeType> struct Body final {
        uint32_t index;
        Material material;
        glm::vec3 position;
        ShapeType shape;
    };

    struct PlaneShapeContext final {
        glm::quat orientation;
        physics::PlaneShape shape;
    };

    struct BoxShapeContext final {
        glm::quat orientation;
        glm::vec3 position;
        physics::BoxShape shape;
    };

    using SphereBody = Body<SphereShape>;
    using PlaneBody = Body<PlaneShapeContext>;
    using BoxBody = Body<BoxShapeContext>;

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

    static std::optional<ContactConstraint> sphereToSphere(
        std::pair<SphereBody, SphereBody> bodies, std::optional<StaticBodyIndex> staticBodyIndex, float epsilon
    ) noexcept;

    static std::optional<ContactConstraint>
    sphereToPlane(std::pair<SphereBody, PlaneBody> bodies, float epsilon) noexcept;

    static std::optional<ContactConstraint> sphereToBox(
        std::pair<SphereBody, BoxBody> bodies, std::optional<StaticBodyIndex> staticBodyIndex, float epsilon
    ) noexcept;

    static std::optional<ContactConstraint> boxToPlane(std::pair<BoxBody, PlaneBody> bodies, float epsilon) noexcept;

    static std::optional<ContactConstraint> boxToBox(
        std::pair<BoxBody, BoxBody> bodies, std::optional<StaticBodyIndex> staticBodyIndex, float epsilon
    ) noexcept;
};

} // namespace vax::physics
