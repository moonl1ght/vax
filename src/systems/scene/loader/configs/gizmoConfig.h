#pragma once

#include "cameraConfig.h"
#include <nlohmann/json.hpp>

#include "paths.h"

namespace vax::scene {

struct GizmoConfig final {
    float cameraViewSize = 1.5f;
    std::string gizmoModelPath = RES_PATH("assets/models/gizmo.glb");
};

inline void to_json(nlohmann::json& json, const GizmoConfig& config) {
    json = {{"cameraViewSize", config.cameraViewSize}, {"gizmoModelPath", config.gizmoModelPath}};
}

inline void from_json(const nlohmann::json& json, GizmoConfig& config) {
    config.cameraViewSize = json.value("cameraViewSize", config.cameraViewSize);
    config.gizmoModelPath = json.value("gizmoModelPath", config.gizmoModelPath);
}

} // namespace vax::scene