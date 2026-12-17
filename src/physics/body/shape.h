#pragma once

#include <glm/glm.hpp>
#include <vector>

#include "physicsComponents.h"

namespace vax::physics {

struct Material final {
    float restitution = 0.0f;
    float staticFriction = 0.5f;
    float dynamicFriction = 0.3f;

    static Material fromRigidBody(const ecs::RigidBodyComponent& rigidBody) noexcept {
        return Material{
            .restitution = rigidBody.restitution,
            .staticFriction = rigidBody.staticFriction,
            .dynamicFriction = rigidBody.dynamicFriction,
        };
    }

    static Material fromStaticRigidBody(const ecs::StaticRigidBodyComponent& staticRigidBody) noexcept {
        return Material{
            .restitution = staticRigidBody.restitution,
            .staticFriction = staticRigidBody.staticFriction,
            .dynamicFriction = staticRigidBody.dynamicFriction,
        };
    }
};

struct SphereShape final {
    float radius;

    static SphereShape fromSphereCollider(const ecs::SphereColliderComponent& sphereCollider) noexcept {
        return SphereShape{.radius = sphereCollider.radius};
    }
};

struct PlaneShape final {
    glm::vec3 normal;
    float distance;

    static PlaneShape fromPlaneCollider(const ecs::PlaneColliderComponent& planeCollider) noexcept {
        return PlaneShape{.normal = planeCollider.normal, .distance = planeCollider.distance};
    }
};

struct BoxShape final {
    glm::vec3 size;

    static BoxShape fromBoxCollider(const ecs::BoxColliderComponent& boxCollider) noexcept {
        return BoxShape{.size = boxCollider.size};
    }
};

struct CylinderShape final {
    float radius;
    float height;

    static CylinderShape fromCylinderCollider(const ecs::CylinderColliderComponent& cylinderCollider) noexcept {
        return CylinderShape{.radius = cylinderCollider.radius, .height = cylinderCollider.height};
    }
};

template <typename T> class ShapeArray final {
  public:
    ShapeArray() = default;
    ~ShapeArray() = default;

    ShapeArray(const ShapeArray& other) = delete;
    ShapeArray(ShapeArray&& other) noexcept = default;
    ShapeArray& operator=(const ShapeArray& other) = delete;
    ShapeArray& operator=(ShapeArray&& other) noexcept = default;

    void addShape(const T& shape, const Material& material, uint32_t bodyIndex) {
        _shapes.push_back(shape);
        _materials.push_back(material);
        _bodyIndices.push_back(bodyIndex);
        ++_size;
    }

    std::span<const T> getShapes() const { return _shapes; }

    std::span<const Material> getMaterials() const { return _materials; }

    std::span<const uint32_t> getBodyIndices() const { return _bodyIndices; }

    size_t size() const { return _size; }

  private:
    size_t _size = 0;
    std::vector<T> _shapes = {};
    std::vector<Material> _materials = {};
    std::vector<uint32_t> _bodyIndices = {};
};

typedef std::tuple<ShapeArray<SphereShape>, ShapeArray<PlaneShape>, ShapeArray<BoxShape>, ShapeArray<CylinderShape>>
    StaticShapeSet;

typedef std::tuple<ShapeArray<SphereShape>, ShapeArray<BoxShape>, ShapeArray<CylinderShape>> DynamicShapeSet;

} // namespace vax::physics