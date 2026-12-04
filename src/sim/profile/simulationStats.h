#pragma once

#include "frameProfiler.h"

namespace vax::sim {

struct SimulationStats final {
    dev::FrameProfiler::FrameInfo simulationFrameInfo;
    std::vector<std::pair<std::string, dev::FrameProfiler::FrameZoneInfo>> frameZoneInfos;
};

} // namespace vax::sim