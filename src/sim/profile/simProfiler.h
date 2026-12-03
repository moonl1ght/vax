#pragma once

#include "frameProfiler.h"
#include "logger.h"
#include "simulationStats.h"
#include "tripleBuffer.h"

namespace vax::sim {

class SimProfiler final {
  public:
    explicit SimProfiler()
        : _simulationFrameProfiler(std::make_unique<dev::FrameProfiler>())
        , _simulationStatsTripleBuffer(
              std::make_unique<core::TripleBuffer<sim::SimulationStats>>(sim::SimulationStats{})
          ) {}

    ~SimProfiler() = default;

    SimProfiler(const SimProfiler&) = delete;
    SimProfiler(SimProfiler&&) = delete;
    SimProfiler& operator=(const SimProfiler&) = delete;
    SimProfiler& operator=(SimProfiler&&) = delete;

    void beginFrame(const std::string& name) noexcept;

    dev::FrameProfiler::FrameInfo endFrame(const std::string& name) noexcept;

    const sim::SimulationStats& acquireSimulationStats() noexcept;

    void writeSimulationStats(const sim::SimulationStats& stats) noexcept;

  private:
    dev::Logger _logger = dev::Logger("SimProfiler");

    std::unique_ptr<dev::FrameProfiler> _simulationFrameProfiler;

    std::unique_ptr<core::TripleBuffer<sim::SimulationStats>> _simulationStatsTripleBuffer;
};

} // namespace vax::sim