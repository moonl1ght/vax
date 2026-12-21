#pragma once

#include <string>
#include <unordered_map>
#include <vector>

#include "entity.h"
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
        const scene::SceneConfig& sceneConfig, const scene::ObjectConfigWithId& config, ecs::Entity entity
    ) noexcept;

    void addJointComponents(const scene::SceneConfig& sceneConfig, const scene::ObjectConfigWithId& config) noexcept;

  private:
    dev::Logger _logger = dev::Logger("PhysicsComponentAdder");

    const float _epsilon = 1e-6f;

    std::reference_wrapper<ecs::World> _world;

    std::unordered_map<std::string, std::vector<ecs::Entity>> _objectEntities;

    bool _addRevoluteJoint(
        const scene::SceneConfig& sceneConfig,
        const scene::ObjectConfigWithId& config,
        ecs::Entity child,
        ecs::Entity parent
    ) noexcept;
};

} // namespace vax::physics