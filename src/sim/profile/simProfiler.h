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

    void beginFrame() noexcept;

    void endFrame() noexcept;

    void beginFrameZone(const std::string& name, int depth = 0) noexcept;

    void endFrameZone(const std::string& name) noexcept;

    void setLoopMode(SimulationConfig::Mode loopMode) noexcept;

    void setFixedFps(float fixedFps) noexcept;

    const sim::SimulationStats& acquireSimulationStats() noexcept;

  private:
    dev::Logger _logger = dev::Logger("SimProfiler");

    dev::Profiler::TimePoint _simulationFrameStartTime;

    SimulationStats _simulationStats;

    std::unordered_map<std::string, std::size_t> _frameZoneInfosIndex;

    std::unique_ptr<dev::FrameProfiler> _simulationFrameProfiler;

    std::unique_ptr<core::TripleBuffer<sim::SimulationStats>> _simulationStatsTripleBuffer;
};

} // namespace vax::sim