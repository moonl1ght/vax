#pragma once

#include "jsonGlm.h"
#include <glm/ext/matrix_float4x4.hpp>
#include <glm/glm.hpp>
#include <glm/gtc/quaternion.hpp>
#include <nlohmann/json.hpp>

#include "types.h"

namespace vax::math {

struct Transform final {
    Transform() noexcept {};

    Transform(const vax::vec3& position, const vax::quat& orientation, const vax::vec3& scale) noexcept
        : _position(position)
        , _orientation(glm::normalize(orientation))
        , _scale(scale) {};

    Transform(glm::mat4 modelMatrix) noexcept {
        _position = glm::vec3(modelMatrix[3]);
        _scale.x = glm::length(glm::vec3(modelMatrix[0]));
        _scale.y = glm::length(glm::vec3(modelMatrix[1]));
        _scale.z = glm::length(glm::vec3(modelMatrix[2]));
        glm::mat3 rotationMatrix(
            glm::vec3(modelMatrix[0]) / _scale.x,
            glm::vec3(modelMatrix[1]) / _scale.y,
            glm::vec3(modelMatrix[2]) / _scale.z
        );
        _orientation = glm::normalize(glm::quat_cast(rotationMatrix));
    }

    void setOrientation(const vax::quat& orientation) noexcept { _orientation = glm::normalize(orientation); }

    vax::quat getOrientation() const noexcept { return _orientation; }

    void setPosition(const vax::vec3& position) noexcept { _position = position; }

    vax::vec3 getPosition() const noexcept { return _position; }

    void setScale(const vax::vec3& scale) noexcept { _scale = scale; }

    vax::vec3 getScale() const noexcept { return _scale; }

    vax::mat4 getModelMatrix() const noexcept {
        vax::mat4 translationMatrix = glm::translate(glm::mat4(1.0f), _position);
        vax::mat4 rotationMatrix = glm::mat4_cast(_orientation);
        vax::mat4 scaleMatrix = glm::scale(glm::mat4(1.0f), _scale);
        return translationMatrix * rotationMatrix * scaleMatrix;
    }

  private:
    vax::vec3 _position = vax::vec3(0.0f, 0.0f, 0.0f);
    vax::quat _orientation = vax::quat(1.0f, 0.0f, 0.0f, 0.0f);
    vax::vec3 _scale = vax::vec3(1.0f, 1.0f, 1.0f);
};

inline void from_json(const nlohmann::json& json, Transform& transform) {
    Transform defaults;
    transform.setPosition(json.value("position", defaults.getPosition()));
    transform.setOrientation(json.value("rotation", glm::eulerAngles(defaults.getOrientation())));
    transform.setScale(json.value("scale", defaults.getScale()));
}

} // namespace vax::math