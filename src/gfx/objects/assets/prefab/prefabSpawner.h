#pragma once

#include "prefab.h"
#include "world.h"

namespace vax::gfx {

struct PrefabSpawner final {
  public:
    struct PrefabSpawnInfo final {
        vax::math::Transform rootTransform = vax::math::Transform();
    };

    static vax::ecs::Entity
    spawnPrefab(ecs::World& world, const Prefab& prefab, const PrefabSpawnInfo& spawnInfo) noexcept;
};

} // namespace vax::gfx