#pragma once

#include <atomic>
#include <cstdint>
#include <memory>

#include "assetsLibrary.h"
#include "logger.h"
#include "physicsEngine.h"
#include "sceneSnapshot.h"
#include "sceneSnapshotWriter.h"
#include "simulationConfig.h"
#include "simulationScene.h"
#include "thread.h"

namespace vax::sim {

class SimulationEngine {
  public:
    enum class Mode {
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

    ~SimulationEngine() { _stop(); }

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

    void run(Mode mode) noexcept;

    void pause() noexcept;

    void resume() noexcept;

    const scene::SceneSnapshot& acquireSceneSnapshot() noexcept;

  private:
    dev::Logger _logger = dev::Logger("SimulationEngine");

    std::atomic<State> _state{State::NOT_STARTED};

    std::shared_ptr<gfx::AssetsLibrary> _assetsLibrary;

    std::unique_ptr<physics::PhysicsEngine> _physicsEngine;

    std::unique_ptr<scene::SimulationScene> _simulationScene;

    std::unique_ptr<scene::SceneSnapshotTripleBuffer> _sceneSnapshotTripleBuffer;

    std::unique_ptr<scene::SceneSnapshotWriter> _sceneSnapshotWriter;

    std::unique_ptr<core::Thread> _thread;

    void _stop() noexcept;
};

} // namespace vax::sim