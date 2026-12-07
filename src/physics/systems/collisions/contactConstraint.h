#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <optional>

#include "shape.h"

namespace vax::physics {

struct ContactConstraint final {
    uint32_t first;
    uint32_t second;
    bool secondIsStatic;

    glm::vec3 normalFromFirstToSecond;
    glm::vec3 localPointFirst;
    glm::vec3 localPointSecond;
    float penetrationDepth;

    float compliance = 0.0f;
    float staticFriction;
    float dynamicFriction;
    float restitution;

    float lambdaNormal = 0.0f;
    float lambdaTangent = 0.0f;

    float normalVelocityBefore;

    static float combineFriction(float first, float second) noexcept { return 0.5f * (first + second); }

    static float combineRestitution(float first, float second) noexcept { return std::max(first, second); }

    static std::optional<ContactConstraint> sphereToSphere(
        uint32_t firstBodyIndex,
        const glm::vec3& firstPosition,
        const SphereShape& firstSphere,
        const Material& firstMaterial,
        uint32_t secondBodyIndex,
        const glm::vec3& secondPosition,
        const SphereShape& secondSphere,
        const Material& secondMaterial,
        bool isSecondStatic,
        float epsilon
    ) noexcept {
        const glm::vec3 delta = secondPosition - firstPosition;
        const float lengthSquared = glm::dot(delta, delta);
        const float radiusSum = firstSphere.radius + secondSphere.radius;

        if (lengthSquared >= radiusSum * radiusSum) [[unlikely]] {
            return std::nullopt;
        }

        const float length = std::sqrt(lengthSquared);

        const glm::vec3 normal = length > epsilon ? delta / length : glm::vec3(0.0f, 1.0f, 0.0f);

        return ContactConstraint{
            .first = firstBodyIndex,
            .second = secondBodyIndex,
            .secondIsStatic = isSecondStatic,
            .normalFromFirstToSecond = normal,
            .localPointFirst = normal * firstSphere.radius,
            .localPointSecond = -normal * secondSphere.radius,
            .penetrationDepth = radiusSum - length,
            .staticFriction = combineFriction(firstMaterial.staticFriction, secondMaterial.staticFriction),
            .dynamicFriction = combineFriction(firstMaterial.dynamicFriction, secondMaterial.dynamicFriction),
            .restitution = combineRestitution(firstMaterial.restitution, secondMaterial.restitution),
            .normalVelocityBefore = 0.0f,
        };
    }

    static std::optional<ContactConstraint> sphereToPlane(
        uint32_t sphereBodyIndex,
        const glm::vec3& spherePosition,
        const SphereShape& sphere,
        const Material& sphereMaterial,
        uint32_t planeBodyIndex,
        const glm::vec3& planePosition,
        const glm::quat& planeOrientation,
        const PlaneShape& plane,
        const Material& planeMaterial
    ) noexcept {
        const glm::vec3 planeNormal = glm::normalize(planeOrientation * plane.normal);
        const float planeOffset = plane.distance + glm::dot(planeNormal, planePosition);
        const float signedDistance = glm::dot(planeNormal, spherePosition) - planeOffset;

        if (signedDistance >= sphere.radius) [[unlikely]] {
            return std::nullopt;
        }

        const glm::vec3 normal = -planeNormal;
        const glm::vec3 contactPointOnPlane = spherePosition - planeNormal * signedDistance;

        return ContactConstraint{
            .first = sphereBodyIndex,
            .second = planeBodyIndex,
            .secondIsStatic = true,
            .normalFromFirstToSecond = normal,
            .localPointFirst = normal * sphere.radius,
            .localPointSecond = contactPointOnPlane - planePosition,
            .penetrationDepth = sphere.radius - signedDistance,
            .staticFriction = combineFriction(sphereMaterial.staticFriction, planeMaterial.staticFriction),
            .dynamicFriction = combineFriction(sphereMaterial.dynamicFriction, planeMaterial.dynamicFriction),
            .restitution = combineRestitution(sphereMaterial.restitution, planeMaterial.restitution),
            .normalVelocityBefore = 0.0f,
        };
    }
};

} // namespace vax::physics
