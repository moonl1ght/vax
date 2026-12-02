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

    explicit WorldSnapshot() noexcept = default;

    ~WorldSnapshot() = default;

    void capture(const World& world) noexcept;

    std::span<const RenderEntitySnapshot> getEntities() const noexcept { return _entities; }

    std::span<RenderEntitySnapshot> getEntities() noexcept { return _entities; }

    const std::vector<uint32_t>& getDrawableModelsInstanceCounts() const noexcept {
        return _drawableModelsInstanceCounts;
    }

    std::vector<uint32_t>& getDrawableModelsInstanceCounts() noexcept { return _drawableModelsInstanceCounts; }

  private:
    std::vector<RenderEntitySnapshot> _entities;
    std::vector<uint32_t> _drawableModelsInstanceCounts;
};

} // namespace vax::ecs
