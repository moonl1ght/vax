#pragma once

#include "bodyStorage.h"

namespace vax::physics {

class KinematicsSystem final {
  public:
    KinematicsSystem(float gravity) noexcept
        : _gravity(glm::vec3(0.0f, gravity, 0.0f)) {}

    ~KinematicsSystem() = default;

    void step(BodyStorage& bodyStorage, float deltaTime) noexcept;

    void updateVelocities(BodyStorage& bodyStorage, float deltaTime) noexcept;

    void setGravity(glm::vec3 gravity) noexcept;

    const glm::vec3& getGravity() const noexcept { return _gravity; }

  private:
    glm::vec3 _gravity;
};

} // namespace vax::physics