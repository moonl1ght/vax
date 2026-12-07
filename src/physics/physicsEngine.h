#pragma once

#include <chrono>

#include "collisionDetector.h"
#include "kinematicsSystem.h"
#include "logger.h"
#include "physicsConfig.h"
#include "physicsWorldUpdater.h"
#include "simProfiler.h"
#include "world.h"
#include "xpbdSolver.h"

namespace vax::physics {

class PhysicsEngine {
  public:
    using Tick60Hz = std::chrono::duration<int64_t, std::ratio<1, 60>>;

    constexpr static auto FIXED_STEP = std::chrono::duration_cast<std::chrono::nanoseconds>(Tick60Hz(1));
    constexpr static auto MAX_ACCUMULATED_TIME = std::chrono::milliseconds(200);

    PhysicsEngine() noexcept = default;

    ~PhysicsEngine() noexcept = default;

    PhysicsEngine(const PhysicsEngine& other) = delete;
    PhysicsEngine& operator=(const PhysicsEngine& other) = delete;
    PhysicsEngine(PhysicsEngine&& other) noexcept = delete;
    PhysicsEngine& operator=(PhysicsEngine&& other) noexcept = delete;

    bool setup(const PhysicsConfig& config) noexcept;

    void step() noexcept;

    void loadWorld(vax::ecs::World* world) noexcept;

    void setSimProfiler(sim::SimProfiler* profiler) noexcept { _profiler = profiler; }

  private:
    float _dt = 0.0f;
    float _sdt = 0.0f;

    dev::Logger _logger = dev::Logger("PhysicsEngine");

    PhysicsConfig _config;

    vax::ecs::World* _world = nullptr;

    std::chrono::nanoseconds _accumulatedTime = std::chrono::nanoseconds::zero();

    sim::SimProfiler* _profiler;

    KinematicsSystem kinematicsSystem;
    CollisionDetector collisionDetector;
    PhysicsWorldUpdater physicsWorldUpdater;
    XPBDSolver xpbdSolver;

    std::vector<vax::ecs::Entity> _entities;
    vax::physics::BodyStorage _bodyStorage;

    std::vector<vax::physics::ContactConstraint> _contactConstraints;

    void _loadPhysics() noexcept;
};

} // namespace vax::physics