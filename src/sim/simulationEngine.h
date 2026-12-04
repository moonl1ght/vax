#pragma once

#include <atomic>
#include <cstdint>
#include <memory>

#include "assetsLibrary.h"
#include "logger.h"
#include "physicsEngine.h"
#include "sceneSnapshot.h"
#include "sceneSnapshotExchange.h"
#include "simProfiler.h"
#include "simulationConfig.h"
#include "simulationScene.h"
#include "simulationStats.h"
#include "thread.h"

namespace vax::sim {

class SimulationEngine {
  public:
    enum class LoopMode {
        CONTROLLABLE,
        INFINITE,
    };

    enum class State : uint8_t {
        RUNNING = 0,
        PAUSED = 1,
        NOT_STARTED = 2,
        STOPPED = 3,
    };

    explicit SimulationEngine() noexcept {};

    ~SimulationEngine() {
        _stop();
        _thread.reset();
    }

    SimulationEngine(const SimulationEngine& other) = delete;
    SimulationEngine& operator=(const SimulationEngine& other) = delete;
    SimulationEngine(SimulationEngine&& other) noexcept = delete;
    SimulationEngine& operator=(SimulationEngine&& other) noexcept = delete;

    bool setup(
        const sim::SimulationConfig& config,
        std::shared_ptr<gfx::AssetsLibrary> assetsLibrary,
        std::unique_ptr<scene::SimulationScene> simulationScene
    ) noexcept;

    State getCurrentState() const noexcept;

    void run(LoopMode mode) noexcept;

    void pause() noexcept;

    void resume() noexcept;

    const scene::SceneSnapshot& acquireSceneSnapshot() noexcept;

    const sim::SimulationStats& acquireSimulationStats() noexcept;

  private:
    dev::Logger _logger = dev::Logger("SimulationEngine");

    SimulationConfig _config;

    std::atomic<State> _state{State::NOT_STARTED};

    std::shared_ptr<gfx::AssetsLibrary> _assetsLibrary;

    std::unique_ptr<physics::PhysicsEngine> _physicsEngine;

    std::unique_ptr<scene::SimulationScene> _simulationScene;

    std::unique_ptr<sim::SceneSnapshotExchange> _sceneSnapshotExchange;

    std::unique_ptr<core::Thread> _thread;

    std::unique_ptr<sim::SimProfiler> _simProfiler;

    time::Timestamp _previousTimestamp;
    double _accumulator = 0.0;
    int _maxFrequency = 60;
    double _baseDt = 1.0 / _maxFrequency;

    void _stop() noexcept;

    void _lockedSimulation() noexcept;

    void _unlockedSimulation() noexcept;

    void _calculateBaseDt(int frequency) noexcept;
};

} // namespace vax::sim