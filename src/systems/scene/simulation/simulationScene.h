#pragma once

#include "logger.h"
#include "world.h"

namespace vax::scene {

class SimulationScene final {
  public:
    explicit SimulationScene(std::unique_ptr<vax::ecs::World> world)
        : _world(std::move(world)) {};

    ~SimulationScene() = default;

    SimulationScene(const SimulationScene&) = delete;
    SimulationScene(SimulationScene&&) noexcept = delete;
    SimulationScene& operator=(const SimulationScene&) = delete;
    SimulationScene& operator=(SimulationScene&&) noexcept = delete;

    ecs::World& getWorld() noexcept { return *_world; }

    const ecs::World& getWorld() const noexcept { return *_world; }

  private:
    dev::Logger _logger = dev::Logger("SimulationScene");

    std::unique_ptr<vax::ecs::World> _world;
};

} // namespace vax::scene