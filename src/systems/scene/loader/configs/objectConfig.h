#pragma once

#include <nlohmann/json.hpp>
#include <string>
#include <vector>

#include "transformConfig.h"

namespace vax::scene {

struct InstanceConfig final {
    TransformConfig transform;
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(InstanceConfig, transform)

struct ObjectConfig final {
    enum class Type {
        Environment,
        Agent,
    };

    enum class ColliderType {
        Box,
        Sphere,
        Plane,
        Cylinder,
        None,
    };

    enum class JointType {
        Revolute,
        Wheel,
        None,
    };

    Type type = Type::Environment;
    std::string prefabId;
    ColliderType colliderType = ColliderType::None;
    JointType jointType = JointType::None;
    std::string colliderId;
    std::string physicsBodyId;
    std::vector<InstanceConfig> instanceConfigs;
    std::string jointId;
    std::string parentObjectId;

    vax::math::Transform getTransformForInstance(uint32_t instanceIndex) const {
        if (instanceConfigs.empty()) {
            return vax::math::Transform();
        }
        return instanceConfigs[instanceIndex].transform.getTransform();
    }
};

using ObjectConfigWithId = std::pair<std::string, ObjectConfig>;

NLOHMANN_JSON_SERIALIZE_ENUM(
    ObjectConfig::Type,
    {
    {ObjectConfig::Type::Environment, "environment"},
    {ObjectConfig::Type::Agent, "agent"},
    }
)

NLOHMANN_JSON_SERIALIZE_ENUM(
    ObjectConfig::ColliderType,
    {
    {ObjectConfig::ColliderType::Box, "box"},
    {ObjectConfig::ColliderType::Sphere, "sphere"},
    {ObjectConfig::ColliderType::Plane, "plane"},
    {ObjectConfig::ColliderType::Cylinder, "cylinder"},
    {ObjectConfig::ColliderType::None, "none"},
    }
)

NLOHMANN_JSON_SERIALIZE_ENUM(
    ObjectConfig::JointType,
    {
    {ObjectConfig::JointType::Revolute, "revolute"},
    {ObjectConfig::JointType::Wheel, "wheel"},
    {ObjectConfig::JointType::None, "none"},
    }
)

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(
    ObjectConfig,
    type,
    prefabId,
    colliderType,
    colliderId,
    physicsBodyId,
    instanceConfigs,
    jointType,
    jointId,
    parentObjectId
)

} // namespace vax::scene
