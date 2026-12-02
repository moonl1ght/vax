#pragma once

#include <memory>

#include "sceneSnapshot.h"
#include "simulationScene.h"
#include "worldSnapshotWriter.h"

namespace vax::scene {

class SceneSnapshotWriter final {
  public:
    explicit SceneSnapshotWriter(scene::SceneSnapshotTripleBuffer& sceneSnapshotBuffer) noexcept
        : _sceneSnapshotBuffer(sceneSnapshotBuffer) {
        _worldSnapshotWriter = std::make_unique<ecs::WorldSnapshotWriter>();
    };

    ~SceneSnapshotWriter() = default;

    SceneSnapshotWriter(const SceneSnapshotWriter&) = delete;
    SceneSnapshotWriter& operator=(const SceneSnapshotWriter&) = delete;
    SceneSnapshotWriter(SceneSnapshotWriter&&) noexcept = delete;
    SceneSnapshotWriter& operator=(SceneSnapshotWriter&&) noexcept = delete;

    void write(const scene::SimulationScene& simulationScene) noexcept;

  private:
    std::reference_wrapper<scene::SceneSnapshotTripleBuffer> _sceneSnapshotBuffer;
    std::unique_ptr<ecs::WorldSnapshotWriter> _worldSnapshotWriter;
};

} // namespace vax::scene