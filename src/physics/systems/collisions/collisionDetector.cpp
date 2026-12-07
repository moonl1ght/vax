#include <glm/glm.hpp>
#include <optional>
#include <span>

#include "collisionDetector.h"

using namespace vax::physics;

void _collectPairs(
    const std::vector<AABB>& first,
    const std::vector<AABB>& second,
    std::vector<CollisionDetector::CollisionPair>& pairs
) noexcept {
    pairs.clear();
    for (size_t i = 0; i < first.size(); ++i) {
        for (size_t j = 0; j < second.size(); ++j) {
            if (first[i].intersects(second[j])) {
                pairs.push_back({static_cast<uint32_t>(i), static_cast<uint32_t>(j)});
            }
        }
    }
}

void _collectSelfPairs(
    const std::vector<AABB>& aabbs,
    std::span<const uint32_t> bodyIndices,
    std::vector<CollisionDetector::CollisionPair>& pairs
) noexcept {
    pairs.clear();
    // TODO: fix this, remove O(n2)
    for (size_t i = 0; i < aabbs.size(); ++i) {
        for (size_t j = i + 1; j < aabbs.size(); ++j) {
            if (bodyIndices[i] == bodyIndices[j]) [[unlikely]] {
                continue;
            }
            if (aabbs[i].intersects(aabbs[j])) {
                pairs.push_back({static_cast<uint32_t>(i), static_cast<uint32_t>(j)});
            }
        }
    }
}

void CollisionDetector::buildDynamicAABB(const BodyStorage& bodyStorage, float dt) noexcept {
    const auto& bodies = bodyStorage.getDynamicBodies();
    const auto& spheres = std::get<ShapeArray<SphereShape>>(bodyStorage.getDynamicShapeSet());
    const auto shapes = spheres.getShapes();
    const auto bodyIndices = spheres.getBodyIndices();

    _dynamicSphereAABBs.clear();
    _dynamicSphereAABBs.reserve(spheres.size());
    for (size_t i = 0; i < spheres.size(); ++i) {
        const auto& body = bodies[bodyIndices[i]];
        AABB aabb = AABB::sphere(body.position, shapes[i].radius);
        const glm::vec3 delta = body.velocity * dt;
        aabb.min += glm::min(delta, glm::vec3(0.0f));
        aabb.max += glm::max(delta, glm::vec3(0.0f));
        _dynamicSphereAABBs.push_back(aabb);
    }
}

void CollisionDetector::buildStaticAABB(const BodyStorage& bodyStorage) noexcept {
    const auto& bodies = bodyStorage.getStaticBodies();
    const auto& shapeSet = bodyStorage.getStaticShapeSet();

    const auto& spheres = std::get<ShapeArray<SphereShape>>(shapeSet);
    _staticSphereAABBs.clear();
    _staticSphereAABBs.reserve(spheres.size());
    for (size_t i = 0; i < spheres.size(); ++i) {
        const auto& body = bodies[spheres.getBodyIndices()[i]];
        _staticSphereAABBs.push_back(AABB::sphere(body.position, spheres.getShapes()[i].radius));
    }

    const auto& planes = std::get<ShapeArray<PlaneShape>>(shapeSet);
    _staticPlaneAABBs.clear();
    _staticPlaneAABBs.reserve(planes.size());
    for (size_t i = 0; i < planes.size(); ++i) {
        const auto& plane = planes.getShapes()[i];
        _staticPlaneAABBs.push_back(AABB::plane(plane.normal, plane.distance));
    }
}

void CollisionDetector::findCollisionPairs(const BodyStorage& bodyStorage) noexcept {
    const auto& dynamicSpheres = std::get<ShapeArray<SphereShape>>(bodyStorage.getDynamicShapeSet());

    _collectSelfPairs(_dynamicSphereAABBs, dynamicSpheres.getBodyIndices(), _dynamicSphereToDynamicSphere);
    _collectPairs(_dynamicSphereAABBs, _staticSphereAABBs, _dynamicSphereToStaticSphere);
    _collectPairs(_dynamicSphereAABBs, _staticPlaneAABBs, _dynamicSphereToStaticPlane);
}

std::vector<ContactConstraint>& CollisionDetector::detectCollisions(const BodyStorage& bodyStorage) noexcept {
    const auto& dynamicBodies = bodyStorage.getDynamicBodies();
    const auto& staticBodies = bodyStorage.getStaticBodies();
    const auto& dynamicSpheres = std::get<ShapeArray<SphereShape>>(bodyStorage.getDynamicShapeSet());
    const auto& staticSpheres = std::get<ShapeArray<SphereShape>>(bodyStorage.getStaticShapeSet());
    const auto& staticPlanes = std::get<ShapeArray<PlaneShape>>(bodyStorage.getStaticShapeSet());

    auto addContact = [&](std::optional<ContactConstraint> contact) {
        if (!contact) {
            return;
        }
        const glm::vec3& firstVelocity = dynamicBodies[contact->first].velocity;
        const glm::vec3 secondVelocity =
            contact->secondIsStatic ? glm::vec3(0.0f) : dynamicBodies[contact->second].velocity;
        contact->normalVelocityBefore = glm::dot(firstVelocity - secondVelocity, contact->normalFromFirstToSecond);
        _contactConstraints.push_back(*contact);
    };

    _contactConstraints.clear();

    for (const auto& pair : _dynamicSphereToDynamicSphere) {
        const uint32_t firstBodyIndex = dynamicSpheres.getBodyIndices()[pair.first];
        const uint32_t secondBodyIndex = dynamicSpheres.getBodyIndices()[pair.second];
        addContact(
            ContactConstraint::sphereToSphere(
                firstBodyIndex,
                dynamicBodies[firstBodyIndex].position,
                dynamicSpheres.getShapes()[pair.first],
                dynamicSpheres.getMaterials()[pair.first],
                secondBodyIndex,
                dynamicBodies[secondBodyIndex].position,
                dynamicSpheres.getShapes()[pair.second],
                dynamicSpheres.getMaterials()[pair.second],
                false,
                _epsilon
            )
        );
    }

    for (const auto& pair : _dynamicSphereToStaticSphere) {
        const uint32_t firstBodyIndex = dynamicSpheres.getBodyIndices()[pair.first];
        const uint32_t secondBodyIndex = staticSpheres.getBodyIndices()[pair.second];
        addContact(
            ContactConstraint::sphereToSphere(
                firstBodyIndex,
                dynamicBodies[firstBodyIndex].position,
                dynamicSpheres.getShapes()[pair.first],
                dynamicSpheres.getMaterials()[pair.first],
                secondBodyIndex,
                staticBodies[secondBodyIndex].position,
                staticSpheres.getShapes()[pair.second],
                staticSpheres.getMaterials()[pair.second],
                true,
                _epsilon
            )
        );
    }

    for (const auto& pair : _dynamicSphereToStaticPlane) {
        const uint32_t sphereBodyIndex = dynamicSpheres.getBodyIndices()[pair.first];
        const uint32_t planeBodyIndex = staticPlanes.getBodyIndices()[pair.second];
        const auto& planeBody = staticBodies[planeBodyIndex];
        addContact(
            ContactConstraint::sphereToPlane(
                sphereBodyIndex,
                dynamicBodies[sphereBodyIndex].position,
                dynamicSpheres.getShapes()[pair.first],
                dynamicSpheres.getMaterials()[pair.first],
                planeBodyIndex,
                planeBody.position,
                planeBody.orientation,
                staticPlanes.getShapes()[pair.second],
                staticPlanes.getMaterials()[pair.second]
            )
        );
    }

    return _contactConstraints;
}
