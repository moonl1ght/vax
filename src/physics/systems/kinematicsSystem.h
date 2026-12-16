#pragma once

#include "bodyStorage.h"
#include "physicsConfig.h"

namespace vax::physics {

class KinematicsSystem final {
  public:
    KinematicsSystem(const PhysicsConfig& physicsConfig) noexcept
        : _gravity(glm::vec3(0.0f, physicsConfig.gravity, 0.0f))
        , _restLinearVelocity(physicsConfig.restLinearVelocity)
        , _restAngularVelocity(physicsConfig.restAngularVelocity)
        , _restTime(physicsConfig.restTime) {}

    ~KinematicsSystem() = default;

    void step(BodyStorage& bodyStorage, float deltaTime) noexcept;

    void updateVelocities(BodyStorage& bodyStorage, float invDeltaTime) noexcept;

    void setGravity(glm::vec3 gravity) noexcept;

    const glm::vec3& getGravity() const noexcept { return _gravity; }

  private:
    glm::vec3 _gravity;
    const float _restLinearVelocity;
    const float _restAngularVelocity;
    const float _restTime;
};

} // namespace vax::physics