#pragma once

#include "world.h"
#include <span>
#include <vector>

namespace vax::ecs {

class WorldSnapshot final {
  public:
    struct RenderEntitySnapshot final {
        ecs::Entity entity;
        ecs::WorldTransformComponent worldTransform;
        ecs::DrawableModelComponent drawableModel;
    };

    WorldSnapshot() = default;
    ~WorldSnapshot() = default;

    WorldSnapshot(const WorldSnapshot&) = delete;
    WorldSnapshot& operator=(const WorldSnapshot&) = delete;
    WorldSnapshot(WorldSnapshot&&) noexcept = default;
    WorldSnapshot& operator=(WorldSnapshot&&) noexcept = default;

    void capture(const World& world) noexcept;

    std::span<const RenderEntitySnapshot> getEntities() const noexcept { return _entities; }

    std::span<RenderEntitySnapshot> getEntities() noexcept { return _entities; }

  private:
    std::vector<RenderEntitySnapshot> _entities;
};

} // namespace vax::ecs
