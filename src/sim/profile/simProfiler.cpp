#include "simProfiler.h"

using namespace vax;
using namespace vax::sim;

void SimProfiler::beginFrame(const std::string& name) noexcept { _simulationFrameProfiler->beginFrame(name); }

dev::FrameProfiler::FrameInfo SimProfiler::endFrame(const std::string& name) noexcept {
    return _simulationFrameProfiler->endFrame(name);
}

const sim::SimulationStats& SimProfiler::acquireSimulationStats() noexcept {
    return _simulationStatsTripleBuffer->read();
}

void SimProfiler::writeSimulationStats(const sim::SimulationStats& stats) noexcept {
    _simulationStatsTripleBuffer->write([&](auto& simStats, std::size_t index) { simStats = stats; });
}