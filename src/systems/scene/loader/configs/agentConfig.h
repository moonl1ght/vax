#pragma once

#include <nlohmann/json.hpp>
#include <string>
#include <vector>

#include "transformConfig.h"

namespace vax::scene {

struct MotorConfig final {
    enum class Mode { VELOCITY, POSITION, UNKNOWN };

    std::string jointName;
    Mode mode = Mode::UNKNOWN;
};

struct LinkFrictionConfig final {
    std::string linkName;
    float staticFriction = 0.5f;
    float dynamicFriction = 0.3f;
};

struct JointDampingConfig final {
    std::string jointName;
    float damping = 0.0f;
};

struct AgentConfig final {
    enum class Format { URDF, UNKNOWN };

    enum class Type { ROVER, UNKNOWN };

    Format format;
    Type type;
    std::string path;
    PositionConfig positionConfig;
    std::vector<MotorConfig> motors;
    std::vector<LinkFrictionConfig> linkFrictions;
    std::vector<JointDampingConfig> jointDampings;
};

using AgentConfigWithId = std::pair<std::string, AgentConfig>;

NLOHMANN_JSON_SERIALIZE_ENUM(
    MotorConfig::Mode,
    {
    {MotorConfig::Mode::UNKNOWN, "unknown"},
    {MotorConfig::Mode::VELOCITY, "velocity"},
    {MotorConfig::Mode::POSITION, "position"},
    }
);

NLOHMANN_JSON_SERIALIZE_ENUM(
    AgentConfig::Format,
    {
    {AgentConfig::Format::URDF, "urdf"},
    {AgentConfig::Format::UNKNOWN, "unknown"},
    }
);

NLOHMANN_JSON_SERIALIZE_ENUM(
    AgentConfig::Type,
    {
    {AgentConfig::Type::ROVER, "rover"},
    {AgentConfig::Type::UNKNOWN, "unknown"},
    }
);

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(MotorConfig, jointName, mode)

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(LinkFrictionConfig, linkName, staticFriction, dynamicFriction)

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(JointDampingConfig, jointName, damping)

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(
    AgentConfig, format, type, path, positionConfig, motors, linkFrictions, jointDampings
)

} // namespace vax::scene