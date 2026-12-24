#pragma once

#include <glm/glm.hpp>
#include <nlohmann/json.hpp>
#include <string>

#include "camera.h"
#include "jsonGlm.h"
#include "vaxMath.h"

namespace vax::scene {

struct CameraConfig final {
    enum class Projection { perspective, orthographic };

    Projection projection = Projection::perspective;
    std::string name;
    glm::vec3 position = glm::vec3(1.0f, 5.0f, -3.0f);
    float viewSize = 1.0f;
    vax::math::Degree fov = 60.0f;
    float nearPlane = 0.1f;
    float farPlane = 100.0f;

    gfx::Camera getCamera() const {
        gfx::Camera camera;
        camera.setProjection(
            projection == Projection::perspective ? gfx::Camera::Projection::perspective
                                                  : gfx::Camera::Projection::orthographic
        );
        camera.setPosition(position);
        camera.setViewSize(viewSize);
        camera.setFov(vax::math::radians_from_degrees(fov));
        camera.setNearPlane(nearPlane);
        camera.setFarPlane(farPlane);
        return camera;
    }
};

NLOHMANN_JSON_SERIALIZE_ENUM(
    CameraConfig::Projection,
    {
    {CameraConfig::Projection::perspective, "perspective"},
    {CameraConfig::Projection::orthographic, "orthographic"},
    }
)

inline void to_json(nlohmann::json& json, const CameraConfig& config) {
    json = {
        {"projection", config.projection},
        {"name", config.name},
        {"position", config.position},
        {"viewSize", config.viewSize},
        {"fov", config.fov},
        {"nearPlane", config.nearPlane},
        {"farPlane", config.farPlane},
    };
}

inline void from_json(const nlohmann::json& json, CameraConfig& config) {
    config.projection = json.value("projection", config.projection);
    config.name = json.value("name", config.name);
    config.position = json.value("position", config.position);
    config.viewSize = json.value("viewSize", config.viewSize);
    config.fov = json.value("fov", config.fov);
    config.nearPlane = json.value("nearPlane", config.nearPlane);
    config.farPlane = json.value("farPlane", config.farPlane);
}

} // namespace vax::scene