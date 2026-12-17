#pragma once

#include <nlohmann/json.hpp>
#include <string>
#include <unordered_map>

#include "revoluteJointConfig.h"
#include "wheelJointConfig.h"

namespace vax::physics {

struct JointConfig final {
    std::unordered_map<std::string, RevoluteJointConfig> revolutes;
    std::unordered_map<std::string, WheelJointConfig> wheels;
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(JointConfig, revolutes, wheels)

} // namespace vax::physics
