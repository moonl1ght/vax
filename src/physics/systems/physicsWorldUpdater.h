#pragma once

#include "physicsComponents.h"
#include "world.h"

namespace vax::physics {

class PhysicsWorldUpdater final {
  public:
    PhysicsWorldUpdater() = default;
    ~PhysicsWorldUpdater() = default;

    void update(vax::ecs::World& world, const BodyStorage& bodyStorage) noexcept;
};

} // namespace vax::physics