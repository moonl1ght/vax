#pragma once

#include "simulationScene.h"
#include "tripleBuffer.h"
#include "worldSnapshot.h"

namespace vax::scene {

class SceneSnapshot final {
  public:
    explicit SceneSnapshot() noexcept {};
    ~SceneSnapshot() = default;

    SceneSnapshot(const SceneSnapshot&) = delete;
    SceneSnapshot(SceneSnapshot&&) noexcept = default;
    SceneSnapshot& operator=(const SceneSnapshot&) = delete;
    SceneSnapshot& operator=(SceneSnapshot&&) noexcept = default;

    void capture(const scene::SimulationScene& simulationScene) noexcept;

    ecs::WorldSnapshot& getWorldSnapshot() noexcept { return _worldSnapshot; }

    const ecs::WorldSnapshot& getWorldSnapshot() const noexcept { return _worldSnapshot; }

  private:
    ecs::WorldSnapshot _worldSnapshot;
};

using SceneSnapshotTripleBuffer = core::TripleBuffer<SceneSnapshot>;

} // namespace vax::scene