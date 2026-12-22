#include "simulationEngine.h"
#include "physicalCore.h"

using namespace vax;
using namespace vax::sim;

bool SimulationEngine::setup(
    const SimulationConfig& config,
    std::shared_ptr<gfx::AssetsLibrary> assetsLibrary,
    std::unique_ptr<scene::SimulationScene> simulationScene
) noexcept {
    _config = config;
    auto sceneSnapshot = scene::SceneSnapshot();
    sceneSnapshot.capture(*simulationScene);
    _sceneSnapshotExchange = std::make_unique<sim::SceneSnapshotExchange>(sceneSnapshot);
    _simProfiler = std::make_unique<sim::SimProfiler>();
    _systemsScheduler = std::make_unique<sim::SystemsScheduler>();
    _simProfiler->setLoopMode(config.loopMode);
    _assetsLibrary = std::move(assetsLibrary);
    _simulationScene = std::move(simulationScene);
    _thread = std::make_unique<core::Thread>();
    if (config.enableThreadAffinity) {
        auto cores = core::PhysicalCore::cores();
        // TODO: update thread affinity, we should pin all threads in the app to cores.
        // For now, It just pins the simulation thread to the third core and non 0 core as 0 core used by main thread.
        if (cores.size() < 3) {
            _logger.error("Less than 3 physical cores found, will not pin thread to any core");
        } else {
            _thread->setPinnedCore(cores[2]);
            _logger.info("Thread pinned to core: ", cores[2].primary_logical_id);
        }
    }

    if (config.physicsConfig) {
        _physicsEngine = std::make_unique<physics::PhysicsEngine>();
        _physicsEngine->setSimProfiler(_simProfiler.get());
        _systemsScheduler->addSystem("physics", _physicsEngine.get(), _config.physicsConfig.value().frequency);
        if (!_physicsEngine->setup(config.physicsConfig.value())) {
            _logger.error("Failed to setup physics engine");
            return false;
        }
        _physicsEngine->loadWorld(&_simulationScene->getWorld());
    }
    _previousTimestamp = time::Timestamp::now();
    _systemsScheduler->setProfiler(_simProfiler.get());
    return true;
}

void SimulationEngine::run(LoopMode mode) noexcept {
    if (mode == LoopMode::CONTROLLABLE) {
        _thread->start([this]() {
            _state.store(State::RUNNING, std::memory_order_release);
            while (true) {
                auto state = _state.load(std::memory_order_acquire);
                if (state == State::STOPPED) [[unlikely]] {
                    break;
                }
                if (state == State::PAUSED) {
                    _state.wait(State::PAUSED, std::memory_order_acquire);
                    continue;
                }
                if (_config.loopMode == SimulationConfig::Mode::LOCKED) {
                    _lockedSimulation();
                } else {
                    _unlockedSimulation();
                }
            }
        });
    } else if (mode == LoopMode::INFINITE) {
        _thread->start([this]() {
            _state.store(State::RUNNING, std::memory_order_release);
            while (true) {
                auto state = _state.load(std::memory_order_acquire);
                if (state == State::STOPPED) [[unlikely]] {
                    break;
                }
                _unlockedSimulation();
            }
        });
    }
}

SimulationEngine::State SimulationEngine::getCurrentState() const noexcept {
    return _state.load(std::memory_order_acquire);
}

void SimulationEngine::pause() noexcept {
    auto expected = State::RUNNING;
    _state.compare_exchange_strong(expected, State::PAUSED, std::memory_order_release);
}

void SimulationEngine::resume() noexcept {
    auto expected = State::PAUSED;
    if (_state.compare_exchange_strong(expected, State::RUNNING, std::memory_order_release)) {
        _state.notify_one();
    }
}

void SimulationEngine::_stop() noexcept {
    _state.store(State::STOPPED, std::memory_order_release);
    _state.notify_one();
}

const scene::SceneSnapshot& SimulationEngine::acquireSceneSnapshot() noexcept {
    return _sceneSnapshotExchange->acquireSceneSnapshot();
}

const sim::SimulationStats& SimulationEngine::acquireSimulationStats() noexcept {
    return _simProfiler->acquireSimulationStats();
}

void SimulationEngine::_lockedSimulation() noexcept {
    auto currentTimestamp = time::Timestamp::now();
    auto frameTime = time::FrameTime::fromDeltaTime(currentTimestamp, _previousTimestamp);
    _previousTimestamp = currentTimestamp;

    SystemsScheduler::SchedulerContext schedulerContext{
        .dt = static_cast<time::DeltaTime>(frameTime.deltaTime.asSeconds()),
        .sceneSnapshotExchange = _sceneSnapshotExchange.get(),
        .simulationScene = _simulationScene.get(),
    };
    _systemsScheduler->step(schedulerContext);
}

void SimulationEngine::_unlockedSimulation() noexcept {}