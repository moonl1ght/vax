#include "systemsScheduler.h"
#include <algorithm>

using namespace vax;
using namespace vax::sim;

void SystemsScheduler::step(time::DeltaTime dt) noexcept {
    _accumulator += std::min(dt, MAX_DELTA_TIME);
    while (_accumulator >= _baseDt) {
        ZoneScopedN("SimulationEngine::_simulation");
        _simProfiler->beginFrame();
        _accumulator -= _baseDt;

        for (auto& system : _systems) {
            system.accumulator += system.frequency;
            if (system.accumulator >= _maxFrequency) {
                _simProfiler->beginFrameZone(system.name);
                system.accumulator -= _maxFrequency;
                system.stepFunc(system.instance);
                _simProfiler->endFrameZone(system.name);
            }
        }

        _simProfiler->endFrame();
    }
}