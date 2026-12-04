#pragma once

#include "frameProfiler.h"
#include "simulationConfig.h"

namespace vax::sim {

struct SimulationStats final {
    dev::FrameProfiler::FrameInfo simulationFrameInfo = {};
    std::vector<dev::FrameProfiler::FrameZoneInfo> frameZoneInfos;
    SimulationConfig::Mode loopMode = SimulationConfig::Mode::UNCAPPED;
    float fixedFps = 0.0f;
    float realTimeFactor = 0.0f;
};

} // namespace vax::sim