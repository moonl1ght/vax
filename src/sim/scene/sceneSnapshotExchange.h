#pragma once

#include "sceneSnapshot.h"
#include "sceneSnapshotWriter.h"

namespace vax::sim {

class SceneSnapshotExchange final {
  public:
    explicit SceneSnapshotExchange(scene::SceneSnapshot& sceneSnapshot) noexcept {
        _sceneSnapshotTripleBuffer = std::make_unique<scene::SceneSnapshotTripleBuffer>(sceneSnapshot);
        _sceneSnapshotWriter = std::make_unique<scene::SceneSnapshotWriter>(*_sceneSnapshotTripleBuffer);
    };

    ~SceneSnapshotExchange() noexcept = default;

    SceneSnapshotExchange(const SceneSnapshotExchange&) = delete;
    SceneSnapshotExchange(SceneSnapshotExchange&&) noexcept = default;
    SceneSnapshotExchange& operator=(const SceneSnapshotExchange&) = delete;
    SceneSnapshotExchange& operator=(SceneSnapshotExchange&&) noexcept = default;

    const scene::SceneSnapshot& acquireSceneSnapshot() noexcept;

    void writeSceneSnapshot(const scene::SimulationScene& simulationScene) noexcept;

  private:
    std::unique_ptr<scene::SceneSnapshotTripleBuffer> _sceneSnapshotTripleBuffer;

    std::unique_ptr<scene::SceneSnapshotWriter> _sceneSnapshotWriter;
};

} // namespace vax::sim