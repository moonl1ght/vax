#include "physicsEngine.h"

#include <glm/glm.hpp>
#include <unordered_map>

using namespace vax::physics;

bool PhysicsEngine::setup(const PhysicsConfig& config) noexcept {
    _config = config;
    _dt = 1.0f / config.frequency;
    _sdt = _dt / config.substeps;
    _invSdt = 1.0f / _sdt;
    _collisionDetector = std::make_unique<CollisionDetector>(config.epsilon);
    _kinematicsSystem = std::make_unique<KinematicsSystem>(config);
    _xpbdSolver = std::make_unique<XPBDSolver>(config.epsilon);
    return true;
}

void PhysicsEngine::loadWorld(vax::ecs::World* world) noexcept {
    _world = world;
    _loadPhysics();
}

void PhysicsEngine::_loadPhysics() noexcept {
    _bodyStorage.clear();
    _contactConstraints.clear();

    _worldSyncEngine.load(*_world, _bodyStorage);

    _collisionDetector->buildStaticAABB(_bodyStorage);
}

void PhysicsEngine::step() noexcept {
    _profiler->beginFrameZone("buildDynamicAABB", 1);
    _collisionDetector->buildDynamicAABB(_bodyStorage, _dt);
    _profiler->endFrameZone("buildDynamicAABB");
    _profiler->beginFrameZone("findCollisionPairs", 1);
    _collisionDetector->findCollisionPairs(_bodyStorage);
    _profiler->endFrameZone("findCollisionPairs");

    _profiler->beginFrameZone("physics substeps", 1);
    for (int i = 0; i < _config.substeps; ++i) {
        _kinematicsSystem->step(_bodyStorage, _sdt);
        auto& contacts = _collisionDetector->detectCollisions(_bodyStorage);
        _xpbdSolver->solveJoints(_bodyStorage);
        _xpbdSolver->solve(_bodyStorage, contacts, _sdt);
        _kinematicsSystem->updateVelocities(_bodyStorage, _invSdt);
        _xpbdSolver->solveJointMotors(_bodyStorage, _sdt);
        _xpbdSolver->solveVelocities(_bodyStorage, contacts, _kinematicsSystem->getGravity(), _sdt);
    }
    _profiler->endFrameZone("physics substeps");

    float alpha = static_cast<float>(_accumulatedTime.count()) / _dt;

    _profiler->beginFrameZone("world sync", 1);
    _worldSyncEngine.sync(*_world, _bodyStorage);
    _profiler->endFrameZone("world sync");
}