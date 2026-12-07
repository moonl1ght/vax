#include "systemsScheduler.h"
#include <algorithm>

using namespace vax;
using namespace vax::sim;

void SystemsScheduler::step(const SchedulerContext& schedulerContext) noexcept {
    _accumulator += std::min(schedulerContext.dt, MAX_DELTA_TIME);
    while (_accumulator >= _baseDt) {
        ZoneScopedN("SimulationEngine::_simulation");
        _profiler->beginFrame();
        _accumulator -= _baseDt;

        for (auto& system : _systems) {
            system.accumulator += system.frequency;
            if (system.accumulator >= _maxFrequency) {
                _profiler->beginFrameZone(system.name);
                system.accumulator -= _maxFrequency;
                system.stepFunc(system.instance);
                _profiler->endFrameZone(system.name);
            }
        }

        _profiler->beginFrameZone("sync scene snapshot");
        _worldUpdater->updateTransforms(schedulerContext.simulationScene->getWorld());
        schedulerContext.sceneSnapshotExchange->writeSceneSnapshot(*schedulerContext.simulationScene);
        _worldUpdater->finilize(schedulerContext.simulationScene->getWorld());
        _profiler->endFrameZone("sync scene snapshot");
        _profiler->endFrame();
    }
}