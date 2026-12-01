#pragma once

#include "prefabConfig.h"
#include "world.h"
#include "logger.h"

namespace vax::physics {

class PhysicsComponentAdder final {
  public:
    PhysicsComponentAdder(ecs::World& world)
        : _world(world) {};

    ~PhysicsComponentAdder() = default;

    PhysicsComponentAdder(const PhysicsComponentAdder&) = delete;
    PhysicsComponentAdder(PhysicsComponentAdder&&) = delete;
    PhysicsComponentAdder& operator=(const PhysicsComponentAdder&) = delete;
    PhysicsComponentAdder& operator=(PhysicsComponentAdder&&) = delete;

    bool addPhysicsComponentsForEntity(const scene::PrefabConfig& prefabConfig, ecs::Entity entity) noexcept;

  private:
    dev::Logger _logger = dev::Logger("PhysicsComponentAdder");

    std::reference_wrapper<ecs::World> _world;
};

} // namespace vax::physics