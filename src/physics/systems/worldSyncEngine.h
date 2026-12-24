#pragma once

#include "bodyStorage.h"
#include "logger.h"
#include "world.h"

namespace vax::physics {

class WorldSyncEngine final {
  public:
    WorldSyncEngine() = default;
    ~WorldSyncEngine() = default;

    void load(const vax::ecs::World& world, BodyStorage& bodyStorage) noexcept;

    void sync(vax::ecs::World& world, const BodyStorage& bodyStorage) noexcept;

  private:
    dev::Logger _logger = dev::Logger("WorldSyncEngine");

    void _loadJoints(const vax::ecs::World& world, BodyStorage& bodyStorage) noexcept;
};

} // namespace vax::physics