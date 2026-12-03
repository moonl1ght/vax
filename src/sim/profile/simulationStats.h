#pragma once

#include "frameProfiler.h"

namespace vax::sim {

struct SimulationStats final {
    dev::FrameProfiler::FrameInfo simulationFrameInfo;
};

} // namespace vax::sim