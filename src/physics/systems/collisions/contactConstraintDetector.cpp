#include "contactConstraintDetector.h"
#include "convexBox.h"
#include "convexContact.h"
#include "convexCylinder.h"

using namespace vax;
using namespace vax::physics;

float _combineFriction(float first, float second) noexcept { return 0.5f * (first + second); }

float _combineRestitution(float first, float second) noexcept { return std::max(first, second); }

std::optional<ContactConstraint> ContactConstraintDetector::sphereToSphere(
    std::pair<ContactConstraint::SphereBody, ContactConstraint::SphereBody> bodies,
    std::optional<StaticBodyIndex> staticBodyIndex
) noexcept {
    auto [first, second] = bodies;
    const glm::vec3 delta = second.position - first.position;
    const float lengthSquared = glm::dot(delta, delta);
    const float radiusSum = first.shape.radius + second.shape.radius;

    if (lengthSquared >= radiusSum * radiusSum) {
        return std::nullopt;
    }

    const float length = std::sqrt(lengthSquared);

    const glm::vec3 normal = length > _epsilon ? delta / length : glm::vec3(0.0f, 1.0f, 0.0f);

    ContactConstraint::BodyConstraint firstBodyConstraint = {
        .index = first.index,
        .localPoint = normal * first.shape.radius,
    };
    ContactConstraint::BodyConstraint secondBodyConstraint = {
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

std::optional<ContactConstraint> ContactConstraintDetector::sphereToPlane(
    std::pair<ContactConstraint::SphereBody, ContactConstraint::PlaneBody> bodies
) noexcept {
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

        ContactConstraint::BodyConstraint firstBodyConstraint = {
            .index = sphere.index,
            .localPoint = normal * sphere.shape.radius,
        };
        ContactConstraint::BodyConstraint secondBodyConstraint = {
            .index = plane.index,
            .localPoint = contactPointOnPlane - plane.position,
        };

        return ContactConstraint{
            .bodies = {firstBodyConstraint, secondBodyConstraint},
            .staticBodyIndex = static_cast<uint32_t>(ContactConstraintDetector::StaticBodyIndex::Second),
            .normalFromFirstToSecond = normal,
            .penetrationDepth = sphere.shape.radius - signedDistance,
            .staticFriction = _combineFriction(sphere.material.staticFriction, plane.material.staticFriction),
            .dynamicFriction = _combineFriction(sphere.material.dynamicFriction, plane.material.dynamicFriction),
            .restitution = _combineRestitution(sphere.material.restitution, plane.material.restitution),
            .normalVelocityBefore = 0.0f,
        };
    }
}

std::optional<ContactConstraint> ContactConstraintDetector::sphereToBox(
    std::pair<ContactConstraint::SphereBody, ContactConstraint::BoxBody> bodies,
    std::optional<StaticBodyIndex> staticBodyIndex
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
        localBoxNormal = distance > _epsilon ? delta / distance : glm::vec3(0.0f, 1.0f, 0.0f);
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

    ContactConstraint::BodyConstraint firstBodyConstraint = {
        .index = sphere.index,
        .localPoint = normal * sphere.shape.radius,
    };
    ContactConstraint::BodyConstraint secondBodyConstraint = {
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

ContactConstraintArray ContactConstraintDetector::boxToPlane(
    std::pair<ContactConstraint::BoxBody, ContactConstraint::PlaneBody> bodies
) noexcept {
    auto [box, plane] = bodies;
    const glm::vec3 planeNormal = glm::normalize(plane.shape.orientation * plane.shape.shape.normal);
    const float planeOffset = plane.shape.shape.distance + glm::dot(planeNormal, plane.position);
    const glm::vec3 halfExtents = box.shape.shape.size * 0.5f;
    const glm::vec3 normal = -planeNormal;

    ContactConstraintArray manifold;
    for (uint32_t i = 0; i < ContactConstraintArray::maxContacts; ++i) {
        const glm::vec3 localCorner = glm::vec3(
            (i & 1u) ? halfExtents.x : -halfExtents.x,
            (i & 2u) ? halfExtents.y : -halfExtents.y,
            (i & 4u) ? halfExtents.z : -halfExtents.z
        );
        const glm::vec3 cornerOffset = box.shape.orientation * localCorner;
        const glm::vec3 corner = box.position + cornerOffset;
        const float signedDistance = glm::dot(planeNormal, corner) - planeOffset;

        if (signedDistance >= 0.0f) {
            continue;
        }

        const glm::vec3 contactPointOnPlane = corner - planeNormal * signedDistance;

        ContactConstraint::BodyConstraint firstBodyConstraint = {
            .index = box.index,
            .localPoint = cornerOffset,
        };
        ContactConstraint::BodyConstraint secondBodyConstraint = {
            .index = plane.index,
            .localPoint = contactPointOnPlane - plane.position,
        };

        manifold.contacts[manifold.count++] = ContactConstraint{
            .bodies = {firstBodyConstraint, secondBodyConstraint},
            .staticBodyIndex = static_cast<uint32_t>(ContactConstraintDetector::StaticBodyIndex::Second),
            .normalFromFirstToSecond = normal,
            .penetrationDepth = -signedDistance,
            .staticFriction = _combineFriction(box.material.staticFriction, plane.material.staticFriction),
            .dynamicFriction = _combineFriction(box.material.dynamicFriction, plane.material.dynamicFriction),
            .restitution = _combineRestitution(box.material.restitution, plane.material.restitution),
            .normalVelocityBefore = 0.0f,
        };
    }
    return manifold;
}

std::optional<ContactConstraint> ContactConstraintDetector::boxToBox(
    std::pair<ContactConstraint::BoxBody, ContactConstraint::BoxBody> bodies,
    std::optional<StaticBodyIndex> staticBodyIndex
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
        if (lengthSquared < _epsilon) {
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

    ContactConstraint::BodyConstraint firstBodyConstraint = {
        .index = first.index,
        .localPoint = pointOnFirst - first.position,
    };
    ContactConstraint::BodyConstraint secondBodyConstraint = {
        .index = second.index,
        .localPoint = pointOnSecond - second.position,
    };

    return ContactConstraint{
        .bodies = {firstBodyConstraint, secondBodyConstraint},
        .staticBodyIndex = static_cast<uint32_t>(ContactConstraintDetector::StaticBodyIndex::Second),
        .normalFromFirstToSecond = normal,
        .penetrationDepth = minOverlap,
        .staticFriction = _combineFriction(first.material.staticFriction, second.material.staticFriction),
        .dynamicFriction = _combineFriction(first.material.dynamicFriction, second.material.dynamicFriction),
        .restitution = _combineRestitution(first.material.restitution, second.material.restitution),
        .normalVelocityBefore = 0.0f,
    };
}

std::optional<ContactConstraint> ContactConstraintDetector::cylinderToCylinder(
    std::pair<ContactConstraint::CylinderBody, ContactConstraint::CylinderBody> bodies,
    std::optional<StaticBodyIndex> staticBodyIndex
) noexcept {
    auto [first, second] = bodies;
    const auto contact = ConvexContactD::findContact(
        ConvexCylinderd(glm::dvec3(0.0), first.shape.orientation, first.shape.shape.radius, first.shape.shape.height),
        ConvexCylinderd(
            glm::dvec3(second.position) - glm::dvec3(first.position),
            second.shape.orientation,
            second.shape.shape.radius,
            second.shape.shape.height
        )
    );
    if (!contact) {
        return std::nullopt;
    }

    ContactConstraint::BodyConstraint firstBodyConstraint = {
        .index = first.index,
        .localPoint = contact->pointOnFirst,
    };
    ContactConstraint::BodyConstraint secondBodyConstraint = {
        .index = second.index,
        .localPoint = static_cast<glm::vec3>(contact->pointOnSecond) - (second.position - first.position),
    };

    return ContactConstraint{
        .bodies = {firstBodyConstraint, secondBodyConstraint},
        .staticBodyIndex = static_cast<uint32_t>(staticBodyIndex.value_or(StaticBodyIndex::None)),
        .normalFromFirstToSecond = contact->normal,
        .penetrationDepth = static_cast<float>(contact->depth),
        .staticFriction = _combineFriction(first.material.staticFriction, second.material.staticFriction),
        .dynamicFriction = _combineFriction(first.material.dynamicFriction, second.material.dynamicFriction),
        .restitution = _combineRestitution(first.material.restitution, second.material.restitution),
        .normalVelocityBefore = 0.0f,
    };
}

std::optional<ContactConstraint> ContactConstraintDetector::cylinderToBox(
    std::pair<ContactConstraint::CylinderBody, ContactConstraint::BoxBody> bodies,
    std::optional<StaticBodyIndex> staticBodyIndex
) noexcept {
    auto [cylinder, box] = bodies;
    const auto contact = ConvexContactD::findContact(
        ConvexCylinderd(
            glm::dvec3(0.0), cylinder.shape.orientation, cylinder.shape.shape.radius, cylinder.shape.shape.height
        ),
        ConvexBoxd(
            glm::dvec3(box.position) - glm::dvec3(cylinder.position), box.shape.orientation, box.shape.shape.size
        )
    );
    if (!contact) {
        return std::nullopt;
    }

    ContactConstraint::BodyConstraint firstBodyConstraint = {
        .index = cylinder.index,
        .localPoint = contact->pointOnFirst,
    };
    ContactConstraint::BodyConstraint secondBodyConstraint = {
        .index = box.index,
        .localPoint = static_cast<glm::vec3>(contact->pointOnSecond) - (box.position - cylinder.position),
    };

    return ContactConstraint{
        .bodies = {firstBodyConstraint, secondBodyConstraint},
        .staticBodyIndex = static_cast<uint32_t>(staticBodyIndex.value_or(StaticBodyIndex::None)),
        .normalFromFirstToSecond = contact->normal,
        .penetrationDepth = static_cast<float>(contact->depth),
        .staticFriction = _combineFriction(cylinder.material.staticFriction, box.material.staticFriction),
        .dynamicFriction = _combineFriction(cylinder.material.dynamicFriction, box.material.dynamicFriction),
        .restitution = _combineRestitution(cylinder.material.restitution, box.material.restitution),
        .normalVelocityBefore = 0.0f,
    };
}

std::optional<ContactConstraint> ContactConstraintDetector::cylinderToPlane(
    std::pair<ContactConstraint::CylinderBody, ContactConstraint::PlaneBody> bodies
) noexcept {
    auto [cylinder, plane] = bodies;
    const glm::vec3 planeNormal = glm::normalize(plane.shape.orientation * plane.shape.shape.normal);
    const float planeOffset = plane.shape.shape.distance + glm::dot(planeNormal, plane.position);
    const float centerDistance = glm::dot(planeNormal, cylinder.position) - planeOffset;
    const glm::vec3 normal = -planeNormal;

    const glm::vec3 axis = cylinder.shape.orientation * glm::vec3(0.0f, 1.0f, 0.0f);
    const glm::vec3 halfAxis = axis * (cylinder.shape.shape.height * 0.5f);

    glm::vec3 down = normal - axis * glm::dot(normal, axis);
    const float downLength = glm::length(down);
    if (downLength > _epsilon) {
        down /= downLength;
    } else {
        const glm::vec3 other = std::abs(axis.x) < 0.5f ? glm::vec3(1.0f, 0.0f, 0.0f) : glm::vec3(0.0f, 1.0f, 0.0f);
        down = glm::normalize(glm::cross(axis, other));
    }
    const glm::vec3 side = glm::cross(axis, down);

    glm::vec3 weightedSum(0.0f);
    float weightSum = 0.0f;
    float maxDepth = 0.0f;
    for (const glm::vec3& capCenter : {halfAxis, -halfAxis}) {
        for (const glm::vec3& direction : {down, side, -down, -side}) {
            const glm::vec3 rimPoint = capCenter + direction * cylinder.shape.shape.radius;
            const float depth = -(centerDistance + glm::dot(planeNormal, rimPoint));
            if (depth <= 0.0f) {
                continue;
            }
            weightedSum += rimPoint * depth;
            weightSum += depth;
            maxDepth = std::max(maxDepth, depth);
        }
    }
    if (weightSum <= 0.0f) {
        return std::nullopt;
    }

    const glm::vec3 center = weightedSum / weightSum;
    const glm::vec3 contactPointOnPlane = center - planeNormal * (centerDistance + glm::dot(planeNormal, center));
    const glm::vec3 contactPointOnCylinder = contactPointOnPlane + normal * maxDepth;

    ContactConstraint::BodyConstraint firstBodyConstraint = {
        .index = cylinder.index,
        .localPoint = contactPointOnCylinder,
    };
    ContactConstraint::BodyConstraint secondBodyConstraint = {
        .index = plane.index,
        .localPoint = contactPointOnPlane + (cylinder.position - plane.position),
    };

    return ContactConstraint{
        .bodies = {firstBodyConstraint, secondBodyConstraint},
        .staticBodyIndex = static_cast<uint32_t>(StaticBodyIndex::Second),
        .normalFromFirstToSecond = normal,
        .penetrationDepth = maxDepth,
        .staticFriction = _combineFriction(cylinder.material.staticFriction, plane.material.staticFriction),
        .dynamicFriction = _combineFriction(cylinder.material.dynamicFriction, plane.material.dynamicFriction),
        .restitution = _combineRestitution(cylinder.material.restitution, plane.material.restitution),
        .normalVelocityBefore = 0.0f,
    };
}

std::optional<ContactConstraint> ContactConstraintDetector::cylinderToSphere(
    std::pair<ContactConstraint::CylinderBody, ContactConstraint::SphereBody> bodies,
    std::optional<StaticBodyIndex> staticBodyIndex
) noexcept {
    auto [cylinder, sphere] = bodies;
    const float radius = cylinder.shape.shape.radius;
    const float halfHeight = cylinder.shape.shape.height * 0.5f;
    const glm::vec3 local = glm::conjugate(cylinder.shape.orientation) * (sphere.position - cylinder.position);
    const float radialLength = std::sqrt(local.x * local.x + local.z * local.z);
    const glm::vec3 radialDirection = radialLength > _epsilon
                                          ? glm::vec3(local.x / radialLength, 0.0f, local.z / radialLength)
                                          : glm::vec3(1.0f, 0.0f, 0.0f);

    glm::vec3 closest;
    glm::vec3 localNormal;
    float distance;

    if (radialLength > radius || std::abs(local.y) > halfHeight) {
        closest = radialDirection * std::min(radialLength, radius);
        closest.y = std::clamp(local.y, -halfHeight, halfHeight);
        const glm::vec3 delta = local - closest;
        const float distanceSquared = glm::dot(delta, delta);
        if (distanceSquared >= sphere.shape.radius * sphere.shape.radius) [[likely]] {
            return std::nullopt;
        }
        distance = std::sqrt(distanceSquared);
        localNormal = distance > _epsilon ? delta / distance : glm::vec3(0.0f, local.y >= 0.0f ? 1.0f : -1.0f, 0.0f);
    } else {
        const float toSide = radius - radialLength;
        const float toCap = halfHeight - std::abs(local.y);
        closest = local;
        if (toCap < toSide) {
            localNormal = glm::vec3(0.0f, local.y >= 0.0f ? 1.0f : -1.0f, 0.0f);
            closest.y = localNormal.y * halfHeight;
            distance = -toCap;
        } else {
            localNormal = radialDirection;
            closest = radialDirection * radius;
            closest.y = local.y;
            distance = -toSide;
        }
    }

    const glm::vec3 normal = cylinder.shape.orientation * localNormal;

    ContactConstraint::BodyConstraint firstBodyConstraint = {
        .index = cylinder.index,
        .localPoint = cylinder.shape.orientation * closest,
    };
    ContactConstraint::BodyConstraint secondBodyConstraint = {
        .index = sphere.index,
        .localPoint = -normal * sphere.shape.radius,
    };

    return ContactConstraint{
        .bodies = {firstBodyConstraint, secondBodyConstraint},
        .staticBodyIndex = static_cast<uint32_t>(staticBodyIndex.value_or(StaticBodyIndex::None)),
        .normalFromFirstToSecond = normal,
        .penetrationDepth = sphere.shape.radius - distance,
        .staticFriction = _combineFriction(cylinder.material.staticFriction, sphere.material.staticFriction),
        .dynamicFriction = _combineFriction(cylinder.material.dynamicFriction, sphere.material.dynamicFriction),
        .restitution = _combineRestitution(cylinder.material.restitution, sphere.material.restitution),
        .normalVelocityBefore = 0.0f,
    };
}
