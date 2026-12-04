#pragma once

#include "frameProfiler.h"
#include "simulationConfig.h"

namespace vax::sim {

struct SimulationStats final {
    dev::FrameProfiler::FrameInfo simulationFrameInfo;
    std::vector<std::pair<std::string, dev::FrameProfiler::FrameZoneInfo>> frameZoneInfos;
    SimulationConfig::Mode loopMode;
    float fixedFps;
    float realTimeFactor;
};

} // namespace vax::sim