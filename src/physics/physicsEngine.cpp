#include "physicsEngine.h"
#include <glm/glm.hpp>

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

    _world->eachComponentEntity<ecs::TransformComponent, ecs::RigidBodyComponent, ecs::SphereColliderComponent>(
        [&](ecs::Entity entity,
            ecs::TransformComponent& transformComponent,
            ecs::RigidBodyComponent& rigidBodyComponent,
            ecs::SphereColliderComponent& sphereColliderComponent) {
            if (_world->hasComponent<ecs::StaticRigidBodyComponent>(entity)) [[unlikely]] {
                return;
            }
            const SphereShape shape = SphereShape::fromSphereCollider(sphereColliderComponent);
            const Material material = Material::fromRigidBody(rigidBodyComponent);
            if (rigidBodyComponent.isStatic()) [[unlikely]] {
                _bodyStorage.addStaticShape(shape, material, StaticBody::fromTransform(entity, transformComponent));
                return;
            }
            DynamicBody dynamicBody =
                DynamicBody::fromTransformAndRigidBody(entity, transformComponent, rigidBodyComponent);
            dynamicBody.invInertiaLocal = glm::vec3(
                2.5f * rigidBodyComponent.invMass / (sphereColliderComponent.radius * sphereColliderComponent.radius)
            );
            _bodyStorage.addDynamicShape(shape, material, dynamicBody);
        }
    );

    _world->eachComponentEntity<ecs::TransformComponent, ecs::RigidBodyComponent, ecs::PlaneColliderComponent>(
        [&](ecs::Entity entity,
            ecs::TransformComponent& transformComponent,
            ecs::RigidBodyComponent& rigidBodyComponent,
            ecs::PlaneColliderComponent& planeColliderComponent) {
            if (_world->hasComponent<ecs::StaticRigidBodyComponent>(entity)) [[unlikely]] {
                return;
            }
            if (!rigidBodyComponent.isStatic()) [[unlikely]] {
                _logger.warning("Plane collider can only be static, treating as static. Entity:", entity.index);
            }
            _bodyStorage.addStaticShape(
                PlaneShape::fromPlaneCollider(planeColliderComponent),
                Material::fromRigidBody(rigidBodyComponent),
                StaticBody::fromTransform(entity, transformComponent)
            );
        }
    );

    _world->eachComponentEntity<ecs::TransformComponent, ecs::RigidBodyComponent, ecs::BoxColliderComponent>(
        [&](ecs::Entity entity,
            ecs::TransformComponent& transformComponent,
            ecs::RigidBodyComponent& rigidBodyComponent,
            ecs::BoxColliderComponent& boxColliderComponent) {
            if (_world->hasComponent<ecs::StaticRigidBodyComponent>(entity)) [[unlikely]] {
                return;
            }
            if (!rigidBodyComponent.isStatic()) [[unlikely]] {
                _logger.warning("Box collider can only be static, treating as static. Entity:", entity.index);
            }
            const glm::vec3 sizeSquared = boxColliderComponent.size * boxColliderComponent.size;
            glm::vec3 invInertiaLocal =
                12.0f * rigidBodyComponent.invMass /
                glm::vec3(sizeSquared.y + sizeSquared.z, sizeSquared.x + sizeSquared.z, sizeSquared.x + sizeSquared.y);
            DynamicBody dynamicBody =
                DynamicBody::fromTransformAndRigidBody(entity, transformComponent, rigidBodyComponent);
            dynamicBody.invInertiaLocal = invInertiaLocal;
            _bodyStorage.addDynamicShape(
                BoxShape::fromBoxCollider(boxColliderComponent),
                Material::fromRigidBody(rigidBodyComponent),
                dynamicBody
            );
        }
    );

    _world->eachComponentEntity<ecs::TransformComponent, ecs::RigidBodyComponent, ecs::CylinderColliderComponent>(
        [&](ecs::Entity entity,
            ecs::TransformComponent& transformComponent,
            ecs::RigidBodyComponent& rigidBodyComponent,
            ecs::CylinderColliderComponent& cylinderColliderComponent) {
            if (_world->hasComponent<ecs::StaticRigidBodyComponent>(entity)) [[unlikely]] {
                return;
            }
            DynamicBody dynamicBody =
                DynamicBody::fromTransformAndRigidBody(entity, transformComponent, rigidBodyComponent);
            const float radiusSquared = cylinderColliderComponent.radius * cylinderColliderComponent.radius;
            const float heightSquared = cylinderColliderComponent.height * cylinderColliderComponent.height;
            const float invInertiaAcross = 12.0f * rigidBodyComponent.invMass / (3.0f * radiusSquared + heightSquared);
            const float invInertiaAlong = 2.0f * rigidBodyComponent.invMass / radiusSquared;
            dynamicBody.invInertiaLocal = glm::vec3(invInertiaAcross, invInertiaAlong, invInertiaAcross);
            _bodyStorage.addDynamicShape(
                CylinderShape::fromCylinderCollider(cylinderColliderComponent),
                Material::fromRigidBody(rigidBodyComponent),
                dynamicBody
            );
        }
    );

    _world->eachComponentEntity<ecs::TransformComponent, ecs::StaticRigidBodyComponent, ecs::SphereColliderComponent>(
        [&](ecs::Entity entity,
            ecs::TransformComponent& transformComponent,
            ecs::StaticRigidBodyComponent& staticRigidBodyComponent,
            ecs::SphereColliderComponent& sphereColliderComponent) {
            _bodyStorage.addStaticShape(
                SphereShape::fromSphereCollider(sphereColliderComponent),
                Material::fromStaticRigidBody(staticRigidBodyComponent),
                StaticBody::fromTransform(entity, transformComponent)
            );
        }
    );

    _world->eachComponentEntity<ecs::TransformComponent, ecs::StaticRigidBodyComponent, ecs::PlaneColliderComponent>(
        [&](ecs::Entity entity,
            ecs::TransformComponent& transformComponent,
            ecs::StaticRigidBodyComponent& staticRigidBodyComponent,
            ecs::PlaneColliderComponent& planeColliderComponent) {
            _bodyStorage.addStaticShape(
                PlaneShape::fromPlaneCollider(planeColliderComponent),
                Material::fromStaticRigidBody(staticRigidBodyComponent),
                StaticBody::fromTransform(entity, transformComponent)
            );
        }
    );

    _world->eachComponentEntity<ecs::TransformComponent, ecs::StaticRigidBodyComponent, ecs::BoxColliderComponent>(
        [&](ecs::Entity entity,
            ecs::TransformComponent& transformComponent,
            ecs::StaticRigidBodyComponent& staticRigidBodyComponent,
            ecs::BoxColliderComponent& boxColliderComponent) {
            _bodyStorage.addStaticShape(
                BoxShape::fromBoxCollider(boxColliderComponent),
                Material::fromStaticRigidBody(staticRigidBodyComponent),
                StaticBody::fromTransform(entity, transformComponent)
            );
        }
    );

    _world->eachComponentEntity<ecs::TransformComponent, ecs::StaticRigidBodyComponent, ecs::CylinderColliderComponent>(
        [&](ecs::Entity entity,
            ecs::TransformComponent& transformComponent,
            ecs::StaticRigidBodyComponent& staticRigidBodyComponent,
            ecs::CylinderColliderComponent& cylinderColliderComponent) {
            _bodyStorage.addStaticShape(
                CylinderShape::fromCylinderCollider(cylinderColliderComponent),
                Material::fromStaticRigidBody(staticRigidBodyComponent),
                StaticBody::fromTransform(entity, transformComponent)
            );
        }
    );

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
        _xpbdSolver->solve(_bodyStorage, contacts, _sdt);
        _kinematicsSystem->updateVelocities(_bodyStorage, _invSdt);
        _xpbdSolver->solveVelocities(_bodyStorage, contacts, _kinematicsSystem->getGravity(), _sdt);
    }
    _profiler->endFrameZone("physics substeps");

    float alpha = static_cast<float>(_accumulatedTime.count()) / _dt;

    _profiler->beginFrameZone("world sync", 1);
    physicsWorldUpdater.update(*_world, _bodyStorage);
    _profiler->endFrameZone("world sync");
}