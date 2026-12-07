#include "physicsEngine.h"
#include <glm/glm.hpp>

using namespace vax::physics;

bool PhysicsEngine::setup(const PhysicsConfig& config) noexcept {
    _config = config;
    _dt = 1.0f / config.frequency;
    _sdt = _dt / config.substeps;
    return true;
}

void PhysicsEngine::loadWorld(vax::ecs::World* world) noexcept {
    _world = world;
    _loadPhysics();
}

void PhysicsEngine::_loadPhysics() noexcept {
    _bodyStorage.clear();
    _contactConstraints.clear();

    auto addDynamicBody = [&](ecs::Entity entity,
                              ecs::TransformComponent& transformComponent,
                              ecs::RigidBodyComponent& rigidBodyComponent,
                              const ShapeCollider& shapeCollider) {
        if (_world->hasComponent<ecs::StaticRigidBodyComponent>(entity)) [[unlikely]] {
            return;
        }
        if (rigidBodyComponent.isStatic()) [[unlikely]] {
            vax::physics::StaticBody staticBody{
                .position = transformComponent.transform.position,
                .orientation = transformComponent.transform.orientation,
                .restitution = rigidBodyComponent.restitution,
                .staticFriction = rigidBodyComponent.staticFriction,
                .dynamicFriction = rigidBodyComponent.dynamicFriction,
                .entity = entity,
            };
            _bodyStorage.addStaticBody(staticBody, shapeCollider);
            return;
        }
        vax::physics::DynamicBody body{
            .position = transformComponent.transform.position,
            .previousPosition = transformComponent.transform.position,
            .velocity = glm::vec3(0.0f),
            .orientation = transformComponent.transform.orientation,
            .entity = entity,
            .rigidBodyComponent = rigidBodyComponent,
        };
        _bodyStorage.addDynamicBody(body, shapeCollider);
    };

    _world->eachComponentEntity<ecs::TransformComponent, ecs::RigidBodyComponent, ecs::SphereColliderComponent>(
        [&](ecs::Entity entity,
            ecs::TransformComponent& transformComponent,
            ecs::RigidBodyComponent& rigidBodyComponent,
            ecs::SphereColliderComponent& shapeColliderComponent) {
            addDynamicBody(entity, transformComponent, rigidBodyComponent, shapeColliderComponent);
        }
    );

    _world->eachComponentEntity<ecs::TransformComponent, ecs::RigidBodyComponent, ecs::PlaneColliderComponent>(
        [&](ecs::Entity entity,
            ecs::TransformComponent& transformComponent,
            ecs::RigidBodyComponent& rigidBodyComponent,
            ecs::PlaneColliderComponent& shapeColliderComponent) {
            addDynamicBody(entity, transformComponent, rigidBodyComponent, shapeColliderComponent);
        }
    );

    auto addStaticBody = [&](ecs::Entity entity,
                             ecs::TransformComponent& transformComponent,
                             ecs::StaticRigidBodyComponent& staticRigidBodyComponent,
                             const ShapeCollider& shapeCollider) {
        vax::physics::StaticBody staticBody{
            .position = transformComponent.transform.position,
            .orientation = transformComponent.transform.orientation,
            .restitution = staticRigidBodyComponent.restitution,
            .staticFriction = staticRigidBodyComponent.staticFriction,
            .dynamicFriction = staticRigidBodyComponent.dynamicFriction,
            .entity = entity,
        };
        _bodyStorage.addStaticBody(staticBody, shapeCollider);
    };

    _world->eachComponentEntity<ecs::TransformComponent, ecs::StaticRigidBodyComponent, ecs::SphereColliderComponent>(
        [&](ecs::Entity entity,
            ecs::TransformComponent& transformComponent,
            ecs::StaticRigidBodyComponent& staticRigidBodyComponent,
            ecs::SphereColliderComponent& shapeColliderComponent) {
            addStaticBody(entity, transformComponent, staticRigidBodyComponent, shapeColliderComponent);
        }
    );

    _world->eachComponentEntity<ecs::TransformComponent, ecs::StaticRigidBodyComponent, ecs::PlaneColliderComponent>(
        [&](ecs::Entity entity,
            ecs::TransformComponent& transformComponent,
            ecs::StaticRigidBodyComponent& staticRigidBodyComponent,
            ecs::PlaneColliderComponent& shapeColliderComponent) {
            addStaticBody(entity, transformComponent, staticRigidBodyComponent, shapeColliderComponent);
        }
    );

    collisionDetector.buildStaticAABB(_bodyStorage);
}

void PhysicsEngine::step() noexcept {
    _profiler->beginFrameZone("buildDynamicAABB", 1);
    collisionDetector.buildDynamicAABB(_bodyStorage, _dt);
    _profiler->endFrameZone("buildDynamicAABB");
    _profiler->beginFrameZone("findCollisionPairs", 1);
    collisionDetector.findCollisionPairs(_bodyStorage);
    _profiler->endFrameZone("findCollisionPairs");

    _profiler->beginFrameZone("physics substeps", 1);
    for (int i = 0; i < _config.substeps; ++i) {
        kinematicsSystem.step(_bodyStorage, _sdt);
        collisionDetector.detectCollisions(_bodyStorage);
        auto& contacts = collisionDetector.getContactConstraints();
        xpbdSolver.solve(_bodyStorage, contacts, _sdt);
        kinematicsSystem.updateVelocities(_bodyStorage, _sdt);
        xpbdSolver.solveVelocities(_bodyStorage, contacts, kinematicsSystem.getGravity(), _sdt);
    }
    _profiler->endFrameZone("physics substeps");

    float alpha = static_cast<float>(_accumulatedTime.count()) / _dt;

    _profiler->beginFrameZone("world sync", 1);
    physicsWorldUpdater.update(*_world, _bodyStorage);
    _profiler->endFrameZone("world sync");
}