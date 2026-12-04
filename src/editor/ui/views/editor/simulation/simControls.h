#pragma once

#include "frameTime.h"
#include "simulationEngine.h"
#include <chrono>
#include <functional>

namespace vax::editor {

class SimControls final {
  public:
    explicit SimControls(sim::SimulationEngine& simulationEngine) noexcept
        : _simulationEngine(simulationEngine) {}

    ~SimControls() = default;

    SimControls(const SimControls&) = delete;
    SimControls(SimControls&&) noexcept = delete;
    SimControls& operator=(const SimControls&) = delete;
    SimControls& operator=(SimControls&&) noexcept = delete;

    void update(const vax::time::FrameTime& frameTime) noexcept;

    sim::SimulationEngine::State getState() const noexcept { return _simulationState; }

    void showStatus() const;

    void showRunButton(float width = 0.0f);

  private:
    std::reference_wrapper<sim::SimulationEngine> _simulationEngine;

    sim::SimulationEngine::State _simulationState = sim::SimulationEngine::State::NOT_STARTED;

    std::chrono::nanoseconds _elapsedTime = std::chrono::nanoseconds::zero();
};

} // namespace vax::editor
