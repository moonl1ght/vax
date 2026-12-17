#pragma once

#include <nlohmann/json.hpp>
#include <unordered_map>

#include "boxColliderConfig.h"
#include "cylinderColliderConfig.h"
#include "planeColliderConfig.h"
#include "sphereColliderConfig.h"

namespace vax::physics {

struct ColliderConfig final {
    std::unordered_map<std::string, BoxColliderConfig> boxes;
    std::unordered_map<std::string, SphereColliderConfig> spheres;
    std::unordered_map<std::string, PlaneColliderConfig> planes;
    std::unordered_map<std::string, CylinderColliderConfig> cylinders;
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(ColliderConfig, boxes, spheres, planes, cylinders)

} // namespace vax::physics