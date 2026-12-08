#pragma once

#include <nlohmann/json.hpp>
#include <string>
#include <vector>

#include "objectPhysicsConfig.h"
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

    std::string id;
    Type type = Type::Environment;
    std::string prefabId;
    std::vector<InstanceConfig> instanceConfigs;
    std::optional<ObjectPhysicsConfig> physicsConfig;

    vax::math::Transform getTransformForInstance(uint32_t instanceIndex) const {
        if (instanceConfigs.empty()) {
            return vax::math::Transform();
        }
        return instanceConfigs[instanceIndex].transform.getTransform();
    }
};

NLOHMANN_JSON_SERIALIZE_ENUM(
    ObjectConfig::Type,
    {
    {ObjectConfig::Type::Environment, "environment"},
    {ObjectConfig::Type::Agent, "agent"},
    }
)

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(ObjectConfig, id, type, prefabId, instanceConfigs, physicsConfig)

} // namespace vax::scene
