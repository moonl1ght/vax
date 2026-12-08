#include <glm/glm.hpp>
#include <optional>
#include <span>

#include "collisionDetector.h"
#include "contactConstraint.h"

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
    const auto sphereShapes = spheres.getShapes();
    const auto sphereBodyIndices = spheres.getBodyIndices();

    _dynamicSphereAABBs.clear();
    _dynamicSphereAABBs.reserve(spheres.size());
    for (size_t i = 0; i < spheres.size(); ++i) {
        const auto& body = bodies[sphereBodyIndices[i]];
        AABB aabb = AABB::sphere(body.position, sphereShapes[i].radius);
        const glm::vec3 delta = body.velocity * dt;
        aabb.min += glm::min(delta, glm::vec3(0.0f));
        aabb.max += glm::max(delta, glm::vec3(0.0f));
        _dynamicSphereAABBs.push_back(aabb);
    }

    const auto& boxes = std::get<ShapeArray<BoxShape>>(bodyStorage.getDynamicShapeSet());
    const auto boxShapes = boxes.getShapes();
    const auto boxBodyIndices = boxes.getBodyIndices();

    _dynamicBoxAABBs.clear();
    _dynamicBoxAABBs.reserve(boxes.size());
    for (size_t i = 0; i < boxes.size(); ++i) {
        const auto& body = bodies[boxBodyIndices[i]];
        AABB aabb = AABB::box(body.position, body.orientation, boxShapes[i].size);
        const glm::vec3 delta = body.velocity * dt;
        aabb.min += glm::min(delta, glm::vec3(0.0f));
        aabb.max += glm::max(delta, glm::vec3(0.0f));
        _dynamicBoxAABBs.push_back(aabb);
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

    const auto& boxes = std::get<ShapeArray<BoxShape>>(shapeSet);
    _staticBoxAABBs.clear();
    _staticBoxAABBs.reserve(boxes.size());
    for (size_t i = 0; i < boxes.size(); ++i) {
        const auto& box = boxes.getShapes()[i];
        const auto& body = bodies[boxes.getBodyIndices()[i]];
        _staticBoxAABBs.push_back(AABB::box(body.position, body.orientation, box.size));
    }
}

void CollisionDetector::findCollisionPairs(const BodyStorage& bodyStorage) noexcept {
    const auto& dynamicSpheres = std::get<ShapeArray<SphereShape>>(bodyStorage.getDynamicShapeSet());
    const auto& dynamicBoxes = std::get<ShapeArray<BoxShape>>(bodyStorage.getDynamicShapeSet());

    _collectSelfPairs(_dynamicSphereAABBs, dynamicSpheres.getBodyIndices(), _dynamicSphereToDynamicSphere);
    _collectPairs(_dynamicSphereAABBs, _dynamicBoxAABBs, _dynamicSphereToDynamicBox);

    _collectPairs(_dynamicSphereAABBs, _staticSphereAABBs, _dynamicSphereToStaticSphere);
    _collectPairs(_dynamicSphereAABBs, _staticBoxAABBs, _dynamicSphereToStaticBox);
    _collectPairs(_dynamicSphereAABBs, _staticPlaneAABBs, _dynamicSphereToStaticPlane);

    _collectSelfPairs(_dynamicBoxAABBs, dynamicBoxes.getBodyIndices(), _dynamicBoxToDynamicBox);

    _collectPairs(_dynamicBoxAABBs, _staticBoxAABBs, _dynamicBoxToStaticBox);
    _collectPairs(_dynamicBoxAABBs, _staticPlaneAABBs, _dynamicBoxToStaticPlane);
    _collectPairs(_dynamicBoxAABBs, _staticSphereAABBs, _dynamicBoxToStaticSphere);
}

std::vector<ContactConstraint>& CollisionDetector::detectCollisions(const BodyStorage& bodyStorage) noexcept {
    const auto& dynamicBodies = bodyStorage.getDynamicBodies();
    const auto& staticBodies = bodyStorage.getStaticBodies();
    const auto& dynamicSpheres = std::get<ShapeArray<SphereShape>>(bodyStorage.getDynamicShapeSet());
    const auto& dynamicBoxes = std::get<ShapeArray<BoxShape>>(bodyStorage.getDynamicShapeSet());
    const auto& staticSpheres = std::get<ShapeArray<SphereShape>>(bodyStorage.getStaticShapeSet());
    const auto& staticPlanes = std::get<ShapeArray<PlaneShape>>(bodyStorage.getStaticShapeSet());
    const auto& staticBoxes = std::get<ShapeArray<BoxShape>>(bodyStorage.getStaticShapeSet());

    auto addContact = [&](std::optional<ContactConstraint> contact) {
        if (!contact) {
            return;
        }
        const glm::vec3 firstVelocity =
            contact->staticBodyIndex == static_cast<uint32_t>(ContactConstraint::StaticBodyIndex::First)
                ? glm::vec3(0.0f)
                : dynamicBodies[contact->bodies.first.index].velocity;
        const glm::vec3 secondVelocity =
            contact->staticBodyIndex == static_cast<uint32_t>(ContactConstraint::StaticBodyIndex::Second)
                ? glm::vec3(0.0f)
                : dynamicBodies[contact->bodies.second.index].velocity;
        contact->normalVelocityBefore = glm::dot(firstVelocity - secondVelocity, contact->normalFromFirstToSecond);
        _contactConstraints.push_back(*contact);
    };

    _contactConstraints.clear();

    for (const auto& pair : _dynamicSphereToDynamicSphere) {
        const uint32_t firstBodyIndex = dynamicSpheres.getBodyIndices()[pair.first];
        const uint32_t secondBodyIndex = dynamicSpheres.getBodyIndices()[pair.second];
        ContactConstraint::SphereBody firstBody = {
            .index = firstBodyIndex,
            .material = dynamicSpheres.getMaterials()[pair.first],
            .position = dynamicBodies[firstBodyIndex].position,
            .shape = dynamicSpheres.getShapes()[pair.first],
        };
        ContactConstraint::SphereBody secondBody = {
            .index = secondBodyIndex,
            .material = dynamicSpheres.getMaterials()[pair.second],
            .position = dynamicBodies[secondBodyIndex].position,
            .shape = dynamicSpheres.getShapes()[pair.second],
        };
        addContact(ContactConstraint::sphereToSphere({firstBody, secondBody}, std::nullopt, _epsilon));
    }

    for (const auto& pair : _dynamicSphereToDynamicBox) {
        const uint32_t firstBodyIndex = dynamicSpheres.getBodyIndices()[pair.first];
        const uint32_t secondBodyIndex = dynamicBoxes.getBodyIndices()[pair.second];
        ContactConstraint::SphereBody firstBody = {
            .index = firstBodyIndex,
            .material = dynamicSpheres.getMaterials()[pair.first],
            .position = dynamicBodies[firstBodyIndex].position,
            .shape = dynamicSpheres.getShapes()[pair.first],
        };
        ContactConstraint::BoxShapeContext boxShapeContext = {
            .orientation = dynamicBodies[secondBodyIndex].orientation,
            .shape = dynamicBoxes.getShapes()[pair.second],
        };
        ContactConstraint::BoxBody secondBody = {
            .index = secondBodyIndex,
            .material = dynamicBoxes.getMaterials()[pair.second],
            .position = dynamicBodies[secondBodyIndex].position,
            .shape = boxShapeContext,
        };
        addContact(ContactConstraint::sphereToBox({firstBody, secondBody}, std::nullopt, _epsilon));
    }

    for (const auto& pair : _dynamicSphereToStaticBox) {
        const uint32_t firstBodyIndex = dynamicSpheres.getBodyIndices()[pair.first];
        const uint32_t secondBodyIndex = staticBoxes.getBodyIndices()[pair.second];
        ContactConstraint::SphereBody firstBody = {
            .index = firstBodyIndex,
            .material = dynamicSpheres.getMaterials()[pair.first],
            .position = dynamicBodies[firstBodyIndex].position,
            .shape = dynamicSpheres.getShapes()[pair.first],
        };
        ContactConstraint::BoxShapeContext boxShapeContext = {
            .orientation = staticBodies[secondBodyIndex].orientation,
            .shape = staticBoxes.getShapes()[pair.second],
        };
        ContactConstraint::BoxBody secondBody = {
            .index = secondBodyIndex,
            .material = staticBoxes.getMaterials()[pair.second],
            .position = staticBodies[secondBodyIndex].position,
            .shape = boxShapeContext,
        };
        addContact(
            ContactConstraint::sphereToBox(
                {firstBody, secondBody}, ContactConstraint::StaticBodyIndex::Second, _epsilon
            )
        );
    }

    for (const auto& pair : _dynamicSphereToStaticSphere) {
        const uint32_t firstBodyIndex = dynamicSpheres.getBodyIndices()[pair.first];
        const uint32_t secondBodyIndex = staticSpheres.getBodyIndices()[pair.second];
        ContactConstraint::SphereBody firstBody = {
            .index = firstBodyIndex,
            .material = dynamicSpheres.getMaterials()[pair.first],
            .position = dynamicBodies[firstBodyIndex].position,
            .shape = dynamicSpheres.getShapes()[pair.first],
        };
        ContactConstraint::SphereBody secondBody = {
            .index = secondBodyIndex,
            .material = staticSpheres.getMaterials()[pair.second],
            .position = staticBodies[secondBodyIndex].position,
            .shape = staticSpheres.getShapes()[pair.second],
        };
        addContact(
            ContactConstraint::sphereToSphere(
                {firstBody, secondBody}, ContactConstraint::StaticBodyIndex::Second, _epsilon
            )
        );
    }

    for (const auto& pair : _dynamicSphereToStaticPlane) {
        const uint32_t sphereBodyIndex = dynamicSpheres.getBodyIndices()[pair.first];
        const uint32_t planeBodyIndex = staticPlanes.getBodyIndices()[pair.second];
        const auto& planeBody = staticBodies[planeBodyIndex];
        ContactConstraint::SphereBody sphere = {
            .index = sphereBodyIndex,
            .material = dynamicSpheres.getMaterials()[pair.first],
            .position = dynamicBodies[sphereBodyIndex].position,
            .shape = dynamicSpheres.getShapes()[pair.first],
        };
        ContactConstraint::PlaneShapeContext planeShapeContext = {
            .orientation = planeBody.orientation,
            .shape = staticPlanes.getShapes()[pair.second],
        };
        ContactConstraint::PlaneBody plane = {
            .index = planeBodyIndex,
            .material = staticPlanes.getMaterials()[pair.second],
            .position = planeBody.position,
            .shape = planeShapeContext,
        };
        addContact(ContactConstraint::sphereToPlane({sphere, plane}, _epsilon));
    }

    for (const auto& pair : _dynamicBoxToStaticBox) {
        const uint32_t firstBodyIndex = dynamicBoxes.getBodyIndices()[pair.first];
        const uint32_t secondBodyIndex = staticBoxes.getBodyIndices()[pair.second];
        ContactConstraint::BoxShapeContext firstBoxShapeContext = {
            .orientation = dynamicBodies[firstBodyIndex].orientation,
            .shape = dynamicBoxes.getShapes()[pair.first],
        };
        ContactConstraint::BoxBody firstBody = {
            .index = firstBodyIndex,
            .material = dynamicBoxes.getMaterials()[pair.first],
            .position = dynamicBodies[firstBodyIndex].position,
            .shape = firstBoxShapeContext,
        };
        ContactConstraint::BoxShapeContext secondBoxShapeContext = {
            .orientation = staticBodies[secondBodyIndex].orientation,
            .shape = staticBoxes.getShapes()[pair.second],
        };
        ContactConstraint::BoxBody secondBody = {
            .index = secondBodyIndex,
            .material = staticBoxes.getMaterials()[pair.second],
            .position = staticBodies[secondBodyIndex].position,
            .shape = secondBoxShapeContext,
        };
        addContact(
            ContactConstraint::boxToBox({firstBody, secondBody}, ContactConstraint::StaticBodyIndex::Second, _epsilon)
        );
    }

    for (const auto& pair : _dynamicBoxToStaticPlane) {
        const uint32_t firstBodyIndex = dynamicBoxes.getBodyIndices()[pair.first];
        const uint32_t secondBodyIndex = staticPlanes.getBodyIndices()[pair.second];
        ContactConstraint::BoxShapeContext boxShapeContext = {
            .orientation = dynamicBodies[firstBodyIndex].orientation,
            .shape = dynamicBoxes.getShapes()[pair.first],
        };
        ContactConstraint::BoxBody firstBody = {
            .index = firstBodyIndex,
            .material = dynamicBoxes.getMaterials()[pair.first],
            .position = dynamicBodies[firstBodyIndex].position,
            .shape = boxShapeContext,
        };
        ContactConstraint::PlaneShapeContext planeShapeContext = {
            .orientation = staticBodies[secondBodyIndex].orientation,
            .shape = staticPlanes.getShapes()[pair.second],
        };
        ContactConstraint::PlaneBody plane = {
            .index = secondBodyIndex,
            .material = staticPlanes.getMaterials()[pair.second],
            .position = staticBodies[secondBodyIndex].position,
            .shape = planeShapeContext,
        };
        addContact(ContactConstraint::boxToPlane({firstBody, plane}, _epsilon));
    }

    for (const auto& pair : _dynamicBoxToStaticSphere) {
        const uint32_t firstBodyIndex = dynamicBoxes.getBodyIndices()[pair.first];
        const uint32_t secondBodyIndex = staticSpheres.getBodyIndices()[pair.second];
        ContactConstraint::BoxShapeContext boxShapeContext = {
            .orientation = dynamicBodies[firstBodyIndex].orientation,
            .shape = dynamicBoxes.getShapes()[pair.first],
        };

        ContactConstraint::BoxBody firstBody = {
            .index = firstBodyIndex,
            .material = dynamicBoxes.getMaterials()[pair.first],
            .position = dynamicBodies[firstBodyIndex].position,
            .shape = boxShapeContext,
        };
        ContactConstraint::SphereBody secondBody = {
            .index = secondBodyIndex,
            .material = staticSpheres.getMaterials()[pair.second],
            .position = staticBodies[secondBodyIndex].position,
            .shape = staticSpheres.getShapes()[pair.second],
        };
        addContact(
            ContactConstraint::sphereToBox({secondBody, firstBody}, ContactConstraint::StaticBodyIndex::First, _epsilon)
        );
    }

    return _contactConstraints;
}
