#pragma once

#include "logger.h"
#include "objectConfig.h"
#include "sceneConfig.h"
#include "world.h"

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

    bool addPhysicsComponentsForObject(
        const scene::SceneConfig& sceneConfig, const scene::ObjectConfig& objectConfig, ecs::Entity entity
    ) noexcept;

  private:
    dev::Logger _logger = dev::Logger("PhysicsComponentAdder");

    std::reference_wrapper<ecs::World> _world;
};

} // namespace vax::physics