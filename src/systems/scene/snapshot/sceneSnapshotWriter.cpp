#include "sceneSnapshotWriter.h"

using namespace vax::scene;

void SceneSnapshotWriter::write(const scene::SimulationScene& simulationScene) noexcept {
    _sceneSnapshotBuffer.get().write([&](scene::SceneSnapshot& sceneSnapshot, uint32_t slotIndex) noexcept {
        _worldSnapshotWriter->write(sceneSnapshot.getWorldSnapshot(), slotIndex, simulationScene.getWorld());
    });
}