#include "sceneSnapshotExchange.h"

using namespace vax;
using namespace vax::sim;

const scene::SceneSnapshot& SceneSnapshotExchange::acquireSceneSnapshot() noexcept {
    return _sceneSnapshotTripleBuffer->read();
}

void SceneSnapshotExchange::writeSceneSnapshot(const scene::SimulationScene& simulationScene) noexcept {
    _sceneSnapshotWriter->write(simulationScene);
}