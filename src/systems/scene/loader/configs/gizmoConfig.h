#pragma once

#include "cameraConfig.h"
#include <nlohmann/json.hpp>

namespace vax::scene {

struct GizmoConfig final {
    CameraConfig cameraConfig = {
        .projection = CameraConfig::Projection::orthographic,
        .name = "gizmo",
        .position = glm::vec3(1.0f, 5.0f, -3.0f),
        .viewSize = 1.5f,
        .fov = 60.0f,
        .nearPlane = 0.1f,
        .farPlane = 100.0f
    };
};

inline void to_json(nlohmann::json& json, const GizmoConfig& config) {
    json = {{"cameraConfig", config.cameraConfig}};
}

inline void from_json(const nlohmann::json& json, GizmoConfig& config) {
    if (auto camera = json.find("cameraConfig"); camera != json.end()) {
        camera->get_to(config.cameraConfig);
    }
}

} // namespace vax::scene