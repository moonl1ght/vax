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
#include "bodyStorage.h"

namespace vax::physics {

class PhysicsEngine {
  public:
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
    float _invSdt = 0.0f;

    dev::Logger _logger = dev::Logger("PhysicsEngine");

    PhysicsConfig _config;

    vax::ecs::World* _world = nullptr;

    std::chrono::nanoseconds _accumulatedTime = std::chrono::nanoseconds::zero();

    sim::SimProfiler* _profiler;

    std::unique_ptr<CollisionDetector> _collisionDetector = nullptr;
    std::unique_ptr<KinematicsSystem> _kinematicsSystem = nullptr;
    std::unique_ptr<XPBDSolver> _xpbdSolver = nullptr;

    PhysicsWorldUpdater physicsWorldUpdater;

    std::vector<vax::ecs::Entity> _entities;
    vax::physics::BodyStorage _bodyStorage;

    std::vector<vax::physics::ContactConstraint> _contactConstraints;

    void _loadPhysics() noexcept;

    void _loadJoints() noexcept;

    void _syncJoints() noexcept;
};

} // namespace vax::physics