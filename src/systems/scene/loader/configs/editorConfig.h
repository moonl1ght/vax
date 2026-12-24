#pragma once

#include <nlohmann/json.hpp>

#include "cameraConfig.h"
#include "gizmoConfig.h"

namespace vax::scene {

struct EditorConfig final {
    GizmoConfig gizmoConfig;
    CameraConfig cameraConfig;
};

inline void to_json(nlohmann::json& json, const EditorConfig& config) {
    json = {
        {"gizmoConfig", config.gizmoConfig},
        {"cameraConfig", config.cameraConfig},
    };
}

inline void from_json(const nlohmann::json& json, EditorConfig& config) {
    if (auto gizmo = json.find("gizmoConfig"); gizmo != json.end()) {
        gizmo->get_to(config.gizmoConfig);
    }
    if (auto camera = json.find("cameraConfig"); camera != json.end()) {
        camera->get_to(config.cameraConfig);
    }
}

} // namespace vax::scene