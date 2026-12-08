#pragma once

#include "jsonOptional.h"
#include "physicsComponents.h"
#include <glm/glm.hpp>
#include <nlohmann/json.hpp>
#include <optional>

namespace vax::scene {
struct ObjectPhysicsConfig final {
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
    ObjectPhysicsConfig::ColliderType,
    {
    {ObjectPhysicsConfig::ColliderType::SPHERE, "sphere"},
    {ObjectPhysicsConfig::ColliderType::PLANE, "plane"},
    {ObjectPhysicsConfig::ColliderType::BOX, "box"},
    {ObjectPhysicsConfig::ColliderType::NONE, "none"},
    }
)

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(ObjectPhysicsConfig::SphereColliderConfig, radius)

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(ObjectPhysicsConfig::BoxColliderConfig, sizeX, sizeY, sizeZ)

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(
    ObjectPhysicsConfig::PlaneColliderConfig, normalX, normalY, normalZ, distance
)

inline void to_json(nlohmann::json& json, const ObjectPhysicsConfig& config) {
    json = {
        {"colliderType", config.colliderType},
        {"invMass", config.invMass},
        {"restitution", config.restitution},
        {"staticFriction", config.staticFriction},
        {"dynamicFriction", config.dynamicFriction},
        {"isStatic", config.isStatic},
        {"sphereColliderConfig", config.sphereColliderConfig},
        {"planeColliderConfig", config.planeColliderConfig},
        {"boxColliderConfig", config.boxColliderConfig},
    };
}

inline void from_json(const nlohmann::json& json, ObjectPhysicsConfig& config) {
    ObjectPhysicsConfig defaults;
    config.invMass = json.value("invMass", defaults.invMass);
    config.restitution = json.value("restitution", defaults.restitution);
    config.staticFriction = json.value("staticFriction", defaults.staticFriction);
    config.dynamicFriction = json.value("dynamicFriction", defaults.dynamicFriction);
    config.isStatic = json.value("isStatic", defaults.isStatic);
    config.sphereColliderConfig =
        json.value("sphereColliderConfig", std::optional<ObjectPhysicsConfig::SphereColliderConfig>{});
    config.planeColliderConfig =
        json.value("planeColliderConfig", std::optional<ObjectPhysicsConfig::PlaneColliderConfig>{});
    config.boxColliderConfig = json.value("boxColliderConfig", std::optional<ObjectPhysicsConfig::BoxColliderConfig>{});

    if (json.contains("colliderType")) {
        json.at("colliderType").get_to(config.colliderType);
        return;
    }
    int filledCount = config.sphereColliderConfig.has_value() + config.planeColliderConfig.has_value();
    if (filledCount != 1) {
        config.colliderType = ObjectPhysicsConfig::ColliderType::NONE;
        return;
    }
    if (config.sphereColliderConfig) {
        config.colliderType = ObjectPhysicsConfig::ColliderType::SPHERE;
    } else if (config.planeColliderConfig) {
        config.colliderType = ObjectPhysicsConfig::ColliderType::PLANE;
    }
}
} // namespace vax::scene
