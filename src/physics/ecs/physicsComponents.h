#pragma once

#include <cstdint>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <limits>
#include <optional>
#include <type_traits>
#include <variant>
#include <vector>

#include "entity.h"
#include "types.h"

namespace vax::ecs {

struct RigidBodyComponent final {
    vax::real invMass = 0.0f; // inverse mass, 1/mass
    vax::real restitution = 0.0f;
    vax::real staticFriction = 0.0f;
    vax::real dynamicFriction = 0.3f;
    vax::real linearDamping = 0.0f;
    vax::real angularDamping = 0.0f;
    vax::real gravityScale = 1.0f;

    // Better to set StaticRigidBodyComponent instead of invMass == 0.0f
    bool isStatic() const noexcept { return invMass == 0.0f; }
}; // 28 bytes

// if entity has RigidBodyComponent and StaticRigidBodyComponent, it treats as static
struct StaticRigidBodyComponent final {
    vax::real restitution = 0.0f;
    vax::real staticFriction = 0.0f;
    vax::real dynamicFriction = 0.3f;
}; // 12 bytes

struct EmptyColliderComponent final {
    vax::vec3 invInertia = vax::vec3(0.0f);
}; // 12 bytes

struct SphereColliderComponent final {
    vax::real radius;
}; // 4 bytes

struct PlaneColliderComponent final {
    vax::vec3 normal;
    vax::real distance;
}; // 16 bytes

struct CapsuleColliderComponent final {
    vax::real radius;
    vax::real height;
}; // 8 bytes

struct BoxColliderComponent final {
    vax::vec3 size;
}; // 12 bytes

struct CylinderColliderComponent final {
    vax::real radius;
    vax::real height;
}; // 8 bytes

struct RevoluteJointComponent final {
    Entity parent;
    vax::vec3 parentAnchor = vax::vec3(0.0f);
    vax::vec3 childAnchor = vax::vec3(0.0f);
    vax::vec3 parentAxis = vax::vec3(0.0f, 1.0f, 0.0f);
    vax::vec3 childAxis = vax::vec3(0.0f, 1.0f, 0.0f);
    vax::real targetSpeed = 0.0f;
    vax::real maxTorque = 0.0f;
}; // 64 bytes

} // namespace vax::ecs