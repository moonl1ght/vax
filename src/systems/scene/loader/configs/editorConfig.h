#pragma once

#include <nlohmann/json.hpp>

#include "cameraConfig.h"
#include "gizmoConfig.h"

namespace vax::scene {

struct EditorConfig final {
    GizmoConfig gizmoConfig;
    CameraConfig cameraConfig;
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(EditorConfig, gizmoConfig, cameraConfig)

} // namespace vax::scene