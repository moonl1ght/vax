#pragma once

#include "world.h"

namespace vax::ecs {

class WorldUpdater final {
  public:
    explicit WorldUpdater() noexcept {};

    ~WorldUpdater() = default;

    WorldUpdater(const WorldUpdater&) = delete;
    WorldUpdater& operator=(const WorldUpdater&) = delete;
    WorldUpdater(WorldUpdater&&) noexcept = delete;
    WorldUpdater& operator=(WorldUpdater&&) noexcept = delete;

    void updateTransforms(ecs::World& world) noexcept;

    void finilize(ecs::World& world) noexcept;

  private:
    std::vector<ecs::Entity> _dirtyEntities;
    std::vector<ecs::Entity> _subtreeStack;

    bool _hasDirtyParent(const ecs::World& world, ecs::Entity entity) const noexcept;

    void _updateSubtreeTransforms(ecs::World& world, ecs::Entity root) noexcept;
};

} // namespace vax::ecs