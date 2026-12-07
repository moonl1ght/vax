#include "sceneSnapshot.h"

using namespace vax;
using namespace vax::scene;

void SceneSnapshot::capture(const scene::SimulationScene& simulationScene) noexcept {
    _worldSnapshot.capture(simulationScene.getWorld());
}