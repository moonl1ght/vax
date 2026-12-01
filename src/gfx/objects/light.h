#pragma once

#include "camera.h"

namespace vax::gfx {
class Light {
  public:
    Light()
        : _camera(Camera())
        , _lightUBOIndex(0) {};

    explicit Light(Camera& camera)
        : _camera(camera) {};

    ~Light() = default;

    Camera& camera() { return _camera; }

    const Camera& camera() const { return _camera; }

    void setCamera(Camera& camera) { _camera = camera; }

    uint32_t lightUBOIndex() const { return _lightUBOIndex; }

    void setLightUBOIndex(uint32_t lightUBOIndex) { _lightUBOIndex = lightUBOIndex; }

    glm::vec3 getColor() const { return _color; }

    void setColor(const glm::vec3& color) { _color = color; }

    float getRadius() const { return _radius; }

    void setRadius(float radius) { _radius = radius; }

  private:
    Camera _camera;
    uint32_t _lightUBOIndex;

    glm::vec3 _color = {1.0f, 1.0f, 1.0f};
    float _radius = 10.0f;
};
} // namespace vax::gfx