#pragma once

#include "logger.h"
#include "sceneSnapshotExchange.h"
#include "simProfiler.h"
#include "tick.h"
#include "worldUpdater.h"

namespace vax::sim {

class SystemsScheduler final {
  public:
    struct SchedulerContext final {
        time::DeltaTime dt;
        sim::SceneSnapshotExchange* sceneSnapshotExchange;
        scene::SimulationScene* simulationScene;
    };

    explicit SystemsScheduler() noexcept { _worldUpdater = std::make_unique<vax::ecs::WorldUpdater>(); }

    ~SystemsScheduler() = default;

    template <typename TSystem> void addSystem(const std::string& name, TSystem* obj, int frequency) {
        _maxFrequency = std::max(_maxFrequency, frequency);
        _baseDt = 1.0 / _maxFrequency;
        auto stepWrapper = [](void* inst) { static_cast<TSystem*>(inst)->step(); };
        SystemSlot slot{static_cast<void*>(obj), name, frequency, 0, stepWrapper};
        _systems.push_back(slot);
    }

    void step(const SchedulerContext& schedulerContext) noexcept;

    void setProfiler(sim::SimProfiler* profiler) {
        _profiler = profiler;
        _profiler->setFixedFps(_maxFrequency);
    }

  private:
    struct SystemSlot final {
        void* instance;
        std::string name;
        int frequency;
        int accumulator = 0;
        void (*stepFunc)(void*);
    };
    constexpr static time::DeltaTime MAX_DELTA_TIME = 0.25;

    dev::Logger _logger = dev::Logger("SystemsScheduler");

    std::unique_ptr<vax::ecs::WorldUpdater> _worldUpdater;

    sim::SimProfiler* _profiler;

    std::vector<SystemSlot> _systems;
    time::DeltaTime _accumulator = 0.0;
    long long _step = 0;
    int _maxFrequency = 60;
    double _baseDt = 1.0 / _maxFrequency;
};

} // namespace vax::sim