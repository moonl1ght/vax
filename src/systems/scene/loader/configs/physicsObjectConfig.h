#pragma once

#include "jsonOptional.h"
#include "physicsComponents.h"
#include <glm/glm.hpp>
#include <nlohmann/json.hpp>
#include <optional>

namespace vax::scene {
struct PhysicsObjectConfig final {
    enum class ColliderType { SPHERE, PLANE, BOX, NONE };

    struct SphereColliderConfig final {
        float radius = 1.0f;

        ecs::SphereColliderComponent getSphereColliderComponent() const {
            return {
                .radius = radius,
            };
        }
    };

    struct PlaneColliderConfig final {
        float normalX = 0.0f;
        float normalY = 0.0f;
        float normalZ = 0.0f;
        float distance = 0.0f;

        ecs::PlaneColliderComponent getPlaneColliderComponent() const {
            return {
                .normal = glm::vec3(normalX, normalY, normalZ),
                .distance = distance,
            };
        }
    };

    struct BoxColliderConfig final {
        float sizeX = 1.0f;
        float sizeY = 1.0f;
        float sizeZ = 1.0f;

        ecs::BoxColliderComponent getBoxColliderComponent() const {
            return {
                .size = glm::vec3(sizeX, sizeY, sizeZ),
            };
        }
    };

    ColliderType colliderType;
    float invMass = 0.0f;
    float restitution = 0.0f;
    float staticFriction = 0.0f;
    float dynamicFriction = 0.3f;
    bool isStatic = false;

    ecs::RigidBodyComponent getRigidBodyComponent() const {
        return {
            .invMass = invMass,
            .restitution = restitution,
            .staticFriction = staticFriction,
            .dynamicFriction = dynamicFriction,
        };
    }

    ecs::StaticRigidBodyComponent getStaticRigidBodyComponent() const {
        return {
            .restitution = restitution,
            .staticFriction = staticFriction,
            .dynamicFriction = dynamicFriction,
        };
    }

    std::optional<SphereColliderConfig> sphereColliderConfig;
    std::optional<PlaneColliderConfig> planeColliderConfig;
    std::optional<BoxColliderConfig> boxColliderConfig;
};

NLOHMANN_JSON_SERIALIZE_ENUM(
    PhysicsObjectConfig::ColliderType,
    {
    {PhysicsObjectConfig::ColliderType::SPHERE, "sphere"},
    {PhysicsObjectConfig::ColliderType::PLANE, "plane"},
    {PhysicsObjectConfig::ColliderType::NONE, "none"},
    }
)

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(PhysicsObjectConfig::SphereColliderConfig, radius)

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(PhysicsObjectConfig::BoxColliderConfig, sizeX, sizeY, sizeZ)

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(
    PhysicsObjectConfig::PlaneColliderConfig, normalX, normalY, normalZ, distance
)

inline void to_json(nlohmann::json& json, const PhysicsObjectConfig& descriptor) {
    json = {
        {"colliderType", descriptor.colliderType},
        {"invMass", descriptor.invMass},
        {"restitution", descriptor.restitution},
        {"staticFriction", descriptor.staticFriction},
        {"dynamicFriction", descriptor.dynamicFriction},
        {"isStatic", descriptor.isStatic},
        {"sphereColliderConfig", descriptor.sphereColliderConfig},
        {"planeColliderConfig", descriptor.planeColliderConfig},
        {"boxColliderConfig", descriptor.boxColliderConfig},
    };
}

inline void from_json(const nlohmann::json& json, PhysicsObjectConfig& config) {
    PhysicsObjectConfig defaults;
    config.invMass = json.value("invMass", defaults.invMass);
    config.restitution = json.value("restitution", defaults.restitution);
    config.staticFriction = json.value("staticFriction", defaults.staticFriction);
    config.dynamicFriction = json.value("dynamicFriction", defaults.dynamicFriction);
    config.isStatic = json.value("isStatic", defaults.isStatic);
    config.sphereColliderConfig =
        json.value("sphereColliderConfig", std::optional<PhysicsObjectConfig::SphereColliderConfig>{});
    config.planeColliderConfig =
        json.value("planeColliderConfig", std::optional<PhysicsObjectConfig::PlaneColliderConfig>{});
    config.boxColliderConfig = json.value("boxColliderConfig", std::optional<PhysicsObjectConfig::BoxColliderConfig>{});

    if (json.contains("colliderType")) {
        json.at("colliderType").get_to(config.colliderType);
        return;
    }
    int filledCount = config.sphereColliderConfig.has_value() + config.planeColliderConfig.has_value();
    if (filledCount != 1) {
        config.colliderType = PhysicsObjectConfig::ColliderType::NONE;
        return;
    }
    if (config.sphereColliderConfig) {
        config.colliderType = PhysicsObjectConfig::ColliderType::SPHERE;
    } else if (config.planeColliderConfig) {
        config.colliderType = PhysicsObjectConfig::ColliderType::PLANE;
    }
}
} // namespace vax::scene
