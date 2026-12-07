#pragma once

#include "entity.h"
#include <cstdint>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <limits>
#include <optional>
#include <type_traits>
#include <variant>
#include <vector>

namespace vax::ecs {

struct RigidBodyComponent final {
    float invMass = 0.0f; // inverse mass, 1/mass
    float restitution = 0.0f;
    float staticFriction = 0.0f;
    float dynamicFriction = 0.3f;
    float linearDamping = 0.0f;
    float angularDamping = 0.0f;
    float gravityScale = 1.0f;

    // Better to set StaticRigidBodyComponent instead of invMass == 0.0f
    bool isStatic() const noexcept { return invMass == 0.0f; }
}; // 28 bytes

// if entity has RigidBodyComponent and StaticRigidBodyComponent, it treats as static
struct StaticRigidBodyComponent final {
    float restitution = 0.0f;
    float staticFriction = 0.0f;
    float dynamicFriction = 0.3f;
}; // 12 bytes

struct EmptyColliderComponent final {};

struct SphereColliderComponent final {
    float radius;
}; // 4 bytes

struct PlaneColliderComponent final {
    glm::vec3 normal;
    float distance;
}; // 16 bytes

struct CapsuleColliderComponent final {
    float radius;
    float height;
}; // 8 bytes

struct BoxColliderComponent final {
    glm::vec3 size;
}; // 12 bytes

struct CylinderColliderComponent final {
    float radius;
    float height;
}; // 8 bytes

} // namespace vax::ecs