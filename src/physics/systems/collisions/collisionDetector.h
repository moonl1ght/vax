#pragma once

#include <cstdint>
#include <vector>

#include "aabb.h"
#include "bodyStorage.h"
#include "contactConstraint.h"
#include "contactConstraintDetector.h"

namespace vax::physics {

class CollisionDetector final {
  public:
    struct CollisionPair final {
        uint32_t first;
        uint32_t second;
    };

    CollisionDetector(float epsilon) noexcept
        : _epsilon(epsilon)
        , _contactConstraintDetector(epsilon) {}

    ~CollisionDetector() = default;

    CollisionDetector(const CollisionDetector& other) = delete;
    CollisionDetector& operator=(const CollisionDetector& other) = delete;
    CollisionDetector(CollisionDetector&& other) noexcept = delete;
    CollisionDetector& operator=(CollisionDetector&& other) noexcept = delete;

    // broad phase
    void buildDynamicAABB(const BodyStorage& bodyStorage, float dt) noexcept;

    void buildStaticAABB(const BodyStorage& bodyStorage) noexcept;

    void findCollisionPairs(const BodyStorage& bodyStorage) noexcept;

    // narrow phase
    std::vector<ContactConstraint>& detectCollisions(const BodyStorage& bodyStorage) noexcept;

  private:
    float _epsilon;

    ContactConstraintDetector _contactConstraintDetector;

    std::vector<AABB> _dynamicSphereAABBs;
    std::vector<AABB> _dynamicBoxAABBs;
    std::vector<AABB> _dynamicCylinderAABBs;

    std::vector<AABB> _staticSphereAABBs;
    std::vector<AABB> _staticPlaneAABBs;
    std::vector<AABB> _staticBoxAABBs;
    std::vector<AABB> _staticCylinderAABBs;

    std::vector<CollisionPair> _dynamicSphereToDynamicSphere;
    std::vector<CollisionPair> _dynamicSphereToDynamicBox;
    std::vector<CollisionPair> _dynamicSphereToDynamicCylinder;

    std::vector<CollisionPair> _dynamicSphereToStaticSphere;
    std::vector<CollisionPair> _dynamicSphereToStaticPlane;
    std::vector<CollisionPair> _dynamicSphereToStaticBox;
    std::vector<CollisionPair> _dynamicSphereToStaticCylinder;

    std::vector<CollisionPair> _dynamicBoxToDynamicBox;
    std::vector<CollisionPair> _dynamicBoxToDynamicCylinder;

    std::vector<CollisionPair> _dynamicBoxToStaticBox;
    std::vector<CollisionPair> _dynamicBoxToStaticPlane;
    std::vector<CollisionPair> _dynamicBoxToStaticSphere;
    std::vector<CollisionPair> _dynamicBoxToStaticCylinder;

    std::vector<CollisionPair> _dynamicCylinderToDynamicCylinder;

    std::vector<CollisionPair> _dynamicCylinderToStaticCylinder;
    std::vector<CollisionPair> _dynamicCylinderToStaticBox;
    std::vector<CollisionPair> _dynamicCylinderToStaticPlane;
    std::vector<CollisionPair> _dynamicCylinderToStaticSphere;

    std::vector<ContactConstraint> _contactConstraints;
};

} // namespace vax::physics
