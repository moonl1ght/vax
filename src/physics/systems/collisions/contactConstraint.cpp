#include "contactConstraint.h"

using namespace vax;
using namespace vax::physics;

float _combineFriction(float first, float second) noexcept { return 0.5f * (first + second); }

float _combineRestitution(float first, float second) noexcept { return std::max(first, second); }

std::optional<ContactConstraint> ContactConstraint::sphereToSphere(
    std::pair<SphereBody, SphereBody> bodies, std::optional<StaticBodyIndex> staticBodyIndex, float epsilon
) noexcept {
    auto [first, second] = bodies;
    const glm::vec3 delta = second.position - first.position;
    const float lengthSquared = glm::dot(delta, delta);
    const float radiusSum = first.shape.radius + second.shape.radius;

    if (lengthSquared >= radiusSum * radiusSum) {
        return std::nullopt;
    }

    const float length = std::sqrt(lengthSquared);

    const glm::vec3 normal = length > epsilon ? delta / length : glm::vec3(0.0f, 1.0f, 0.0f);

    BodyConstraint firstBodyConstraint = {
        .index = first.index,
        .localPoint = normal * first.shape.radius,
    };
    BodyConstraint secondBodyConstraint = {
        .index = second.index,
        .localPoint = -normal * second.shape.radius,
    };

    return ContactConstraint{
        .bodies = {firstBodyConstraint, secondBodyConstraint},
        .staticBodyIndex = static_cast<uint32_t>(staticBodyIndex.value_or(StaticBodyIndex::None)),
        .normalFromFirstToSecond = normal,
        .penetrationDepth = radiusSum - length,
        .staticFriction = _combineFriction(first.material.staticFriction, second.material.staticFriction),
        .dynamicFriction = _combineFriction(first.material.dynamicFriction, second.material.dynamicFriction),
        .restitution = _combineRestitution(first.material.restitution, second.material.restitution),
        .normalVelocityBefore = 0.0f,
    };
}

std::optional<ContactConstraint>
ContactConstraint::sphereToPlane(std::pair<SphereBody, PlaneBody> bodies, float epsilon) noexcept {
    {
        auto [sphere, plane] = bodies;
        const glm::vec3 planeNormal = glm::normalize(plane.shape.orientation * plane.shape.shape.normal);
        const float planeOffset = plane.shape.shape.distance + glm::dot(planeNormal, plane.position);
        const float signedDistance = glm::dot(planeNormal, sphere.position) - planeOffset;

        if (signedDistance >= sphere.shape.radius) {
            return std::nullopt;
        }

        const glm::vec3 normal = -planeNormal;
        const glm::vec3 contactPointOnPlane = sphere.position - planeNormal * signedDistance;

        BodyConstraint firstBodyConstraint = {
            .index = sphere.index,
            .localPoint = normal * sphere.shape.radius,
        };
        BodyConstraint secondBodyConstraint = {
            .index = plane.index,
            .localPoint = contactPointOnPlane - plane.position,
        };

        return ContactConstraint{
            .bodies = {firstBodyConstraint, secondBodyConstraint},
            .staticBodyIndex = static_cast<uint32_t>(StaticBodyIndex::Second),
            .normalFromFirstToSecond = normal,
            .penetrationDepth = sphere.shape.radius - signedDistance,
            .staticFriction = _combineFriction(sphere.material.staticFriction, plane.material.staticFriction),
            .dynamicFriction = _combineFriction(sphere.material.dynamicFriction, plane.material.dynamicFriction),
            .restitution = _combineRestitution(sphere.material.restitution, plane.material.restitution),
            .normalVelocityBefore = 0.0f,
        };
    }
}

std::optional<ContactConstraint> ContactConstraint::sphereToBox(
    std::pair<SphereBody, BoxBody> bodies, std::optional<StaticBodyIndex> staticBodyIndex, float epsilon
) noexcept {
    auto [sphere, box] = bodies;
    const glm::vec3 halfExtents = box.shape.shape.size * 0.5f;
    const glm::vec3 local = glm::conjugate(box.shape.orientation) * (sphere.position - box.position);
    glm::vec3 closest = glm::clamp(local, -halfExtents, halfExtents);

    glm::vec3 localBoxNormal;
    float distance;

    if (closest != local) {
        const glm::vec3 delta = local - closest;
        const float distanceSquared = glm::dot(delta, delta);
        if (distanceSquared >= sphere.shape.radius * sphere.shape.radius) [[likely]] {
            return std::nullopt;
        }
        distance = std::sqrt(distanceSquared);
        localBoxNormal = distance > epsilon ? delta / distance : glm::vec3(0.0f, 1.0f, 0.0f);
    } else {
        const glm::vec3 toFace = halfExtents - glm::abs(local);
        const int axis = toFace.x < toFace.y ? (toFace.x < toFace.z ? 0 : 2) : (toFace.y < toFace.z ? 1 : 2);
        const float sign = local[axis] >= 0.0f ? 1.0f : -1.0f;
        localBoxNormal = glm::vec3(0.0f);
        localBoxNormal[axis] = sign;
        closest[axis] = sign * halfExtents[axis];
        distance = -toFace[axis];
    }

    const glm::vec3 normal = -(box.shape.orientation * localBoxNormal);
    const glm::vec3 contactPointOnBox = box.shape.position + box.shape.orientation * closest;

    BodyConstraint firstBodyConstraint = {
        .index = sphere.index,
        .localPoint = normal * sphere.shape.radius,
    };
    BodyConstraint secondBodyConstraint = {
        .index = box.index,
        .localPoint = contactPointOnBox - box.shape.position,
    };

    return ContactConstraint{
        .bodies = {firstBodyConstraint, secondBodyConstraint},
        .staticBodyIndex = static_cast<uint32_t>(staticBodyIndex.value_or(StaticBodyIndex::None)),
        .normalFromFirstToSecond = normal,
        .penetrationDepth = sphere.shape.radius - distance,
        .staticFriction = _combineFriction(sphere.material.staticFriction, box.material.staticFriction),
        .dynamicFriction = _combineFriction(sphere.material.dynamicFriction, box.material.dynamicFriction),
        .restitution = _combineRestitution(sphere.material.restitution, box.material.restitution),
        .normalVelocityBefore = 0.0f,
    };
}

std::optional<ContactConstraint>
ContactConstraint::boxToPlane(std::pair<BoxBody, PlaneBody> bodies, float epsilon) noexcept {
    {
        auto [box, plane] = bodies;
        const glm::vec3 planeNormal = glm::normalize(plane.shape.orientation * plane.shape.shape.normal);
        const float planeOffset = plane.shape.shape.distance + glm::dot(planeNormal, plane.position);
        const glm::vec3 halfExtents = box.shape.shape.size * 0.5f;

        const glm::vec3 localDirection = glm::conjugate(box.shape.orientation) * -planeNormal;
        const glm::vec3 localCorner = glm::vec3(
            localDirection.x >= 0.0f ? halfExtents.x : -halfExtents.x,
            localDirection.y >= 0.0f ? halfExtents.y : -halfExtents.y,
            localDirection.z >= 0.0f ? halfExtents.z : -halfExtents.z
        );
        const glm::vec3 corner = box.shape.position + box.shape.orientation * localCorner;
        const float signedDistance = glm::dot(planeNormal, corner) - planeOffset;

        if (signedDistance >= 0.0f) {
            return std::nullopt;
        }

        const glm::vec3 normal = -planeNormal;
        const glm::vec3 contactPointOnPlane = corner - planeNormal * signedDistance;

        BodyConstraint firstBodyConstraint = {
            .index = box.index,
            .localPoint = corner - box.shape.position,
        };
        BodyConstraint secondBodyConstraint = {
            .index = plane.index,
            .localPoint = contactPointOnPlane - plane.position,
        };

        return ContactConstraint{
            .bodies = {firstBodyConstraint, secondBodyConstraint},
            .staticBodyIndex = static_cast<uint32_t>(StaticBodyIndex::Second),
            .normalFromFirstToSecond = normal,
            .penetrationDepth = -signedDistance,
            .staticFriction = _combineFriction(box.material.staticFriction, plane.material.staticFriction),
            .dynamicFriction = _combineFriction(box.material.dynamicFriction, plane.material.dynamicFriction),
            .restitution = _combineRestitution(box.material.restitution, plane.material.restitution),
            .normalVelocityBefore = 0.0f,
        };
    }
}

std::optional<ContactConstraint> ContactConstraint::boxToBox(
    std::pair<BoxBody, BoxBody> bodies, std::optional<StaticBodyIndex> staticBodyIndex, float epsilon
) noexcept {
    auto [first, second] = bodies;
    const glm::mat3 firstAxes = glm::mat3_cast(first.shape.orientation);
    const glm::mat3 secondAxes = glm::mat3_cast(second.shape.orientation);
    const glm::vec3 firstHalf = first.shape.shape.size * 0.5f;
    const glm::vec3 secondHalf = second.shape.shape.size * 0.5f;
    const glm::vec3 offset = second.position - first.position;

    float minOverlap = std::numeric_limits<float>::max();
    glm::vec3 bestAxis(0.0f);

    auto testAxis = [&](glm::vec3 axis, float bias) {
        const float lengthSquared = glm::dot(axis, axis);
        if (lengthSquared < epsilon) {
            return true;
        }
        axis /= std::sqrt(lengthSquared);
        const float firstRadius = firstHalf.x * std::abs(glm::dot(axis, firstAxes[0])) +
                                  firstHalf.y * std::abs(glm::dot(axis, firstAxes[1])) +
                                  firstHalf.z * std::abs(glm::dot(axis, firstAxes[2]));
        const float secondRadius = secondHalf.x * std::abs(glm::dot(axis, secondAxes[0])) +
                                   secondHalf.y * std::abs(glm::dot(axis, secondAxes[1])) +
                                   secondHalf.z * std::abs(glm::dot(axis, secondAxes[2]));
        const float distance = glm::dot(offset, axis);
        const float overlap = firstRadius + secondRadius - std::abs(distance);
        if (overlap <= 0.0f) {
            return false;
        }
        if (overlap * bias < minOverlap) {
            minOverlap = overlap;
            bestAxis = distance >= 0.0f ? axis : -axis;
        }
        return true;
    };

    for (int i = 0; i < 3; ++i) {
        if (!testAxis(firstAxes[i], 1.0f) || !testAxis(secondAxes[i], 1.0f)) {
            return std::nullopt;
        }
    }
    for (int i = 0; i < 3; ++i) {
        for (int j = 0; j < 3; ++j) {
            if (!testAxis(glm::cross(firstAxes[i], secondAxes[j]), 1.05f)) {
                return std::nullopt;
            }
        }
    }

    const glm::vec3 normal = bestAxis;
    glm::vec3 pointOnFirst = first.position;
    for (int i = 0; i < 3; ++i) {
        pointOnFirst += firstAxes[i] * (glm::dot(normal, firstAxes[i]) >= 0.0f ? firstHalf[i] : -firstHalf[i]);
    }
    const glm::vec3 pointOnSecond = pointOnFirst - normal * minOverlap;

    BodyConstraint firstBodyConstraint = {
        .index = first.index,
        .localPoint = pointOnFirst - first.position,
    };
    BodyConstraint secondBodyConstraint = {
        .index = second.index,
        .localPoint = pointOnSecond - second.position,
    };

    return ContactConstraint{
        .bodies = {firstBodyConstraint, secondBodyConstraint},
        .staticBodyIndex = static_cast<uint32_t>(StaticBodyIndex::Second),
        .normalFromFirstToSecond = normal,
        .penetrationDepth = minOverlap,
        .staticFriction = _combineFriction(first.material.staticFriction, second.material.staticFriction),
        .dynamicFriction = _combineFriction(first.material.dynamicFriction, second.material.dynamicFriction),
        .restitution = _combineRestitution(first.material.restitution, second.material.restitution),
        .normalVelocityBefore = 0.0f,
    };
}
