#include "worldSyncEngine.h"

using namespace vax::physics;

void WorldSyncEngine::sync(vax::ecs::World& world, const BodyStorage& bodyStorage) noexcept {
    for (size_t i = 0; i < bodyStorage.getDynamicBodies().size(); ++i) {
        auto& body = bodyStorage.getDynamicBodies()[i];
        auto transformComponent = world.getComponentFor<ecs::TransformComponent>(body.entity);
        if (transformComponent) [[likely]] {
            transformComponent->transform.setPosition(body.position);
            transformComponent->transform.setOrientation(body.orientation);
            world.addComponentFor<ecs::TransformDirtyComponent>(body.entity);
        }
    }
}

void WorldSyncEngine::load(const vax::ecs::World& world, BodyStorage& bodyStorage) noexcept {
    world.eachComponentEntity<ecs::TransformComponent, ecs::RigidBodyComponent, ecs::SphereColliderComponent>(
        [&](ecs::Entity entity,
            const ecs::TransformComponent& transformComponent,
            const ecs::RigidBodyComponent& rigidBodyComponent,
            const ecs::SphereColliderComponent& sphereColliderComponent) {
            if (world.hasComponent<ecs::StaticRigidBodyComponent>(entity)) [[unlikely]] {
                return;
            }
            const SphereShape shape = SphereShape::fromSphereCollider(sphereColliderComponent);
            const Material material = Material::fromRigidBody(rigidBodyComponent);
            if (rigidBodyComponent.isStatic()) [[unlikely]] {
                bodyStorage.addStaticShape(shape, material, StaticBody::fromTransform(entity, transformComponent));
                return;
            }
            DynamicBody dynamicBody =
                DynamicBody::fromTransformAndRigidBody(entity, transformComponent, rigidBodyComponent);
            dynamicBody.invInertiaLocal = glm::vec3(
                2.5f * rigidBodyComponent.invMass / (sphereColliderComponent.radius * sphereColliderComponent.radius)
            );
            bodyStorage.addDynamicShape(shape, material, dynamicBody);
        }
    );

    world.eachComponentEntity<ecs::TransformComponent, ecs::RigidBodyComponent, ecs::PlaneColliderComponent>(
        [&](ecs::Entity entity,
            const ecs::TransformComponent& transformComponent,
            const ecs::RigidBodyComponent& rigidBodyComponent,
            const ecs::PlaneColliderComponent& planeColliderComponent) {
            if (world.hasComponent<ecs::StaticRigidBodyComponent>(entity)) [[unlikely]] {
                return;
            }
            if (!rigidBodyComponent.isStatic()) [[unlikely]] {
                _logger.warning("Plane collider can only be static, treating as static. Entity:", entity.index);
            }
            bodyStorage.addStaticShape(
                PlaneShape::fromPlaneCollider(planeColliderComponent),
                Material::fromRigidBody(rigidBodyComponent),
                StaticBody::fromTransform(entity, transformComponent)
            );
        }
    );

    world.eachComponentEntity<ecs::TransformComponent, ecs::RigidBodyComponent, ecs::BoxColliderComponent>(
        [&](ecs::Entity entity,
            const ecs::TransformComponent& transformComponent,
            const ecs::RigidBodyComponent& rigidBodyComponent,
            const ecs::BoxColliderComponent& boxColliderComponent) {
            if (world.hasComponent<ecs::StaticRigidBodyComponent>(entity)) [[unlikely]] {
                return;
            }
            const glm::vec3 sizeSquared = boxColliderComponent.size * boxColliderComponent.size;
            glm::vec3 invInertiaLocal =
                12.0f * rigidBodyComponent.invMass /
                glm::vec3(sizeSquared.y + sizeSquared.z, sizeSquared.x + sizeSquared.z, sizeSquared.x + sizeSquared.y);
            DynamicBody dynamicBody =
                DynamicBody::fromTransformAndRigidBody(entity, transformComponent, rigidBodyComponent);
            dynamicBody.invInertiaLocal = invInertiaLocal;
            bodyStorage.addDynamicShape(
                BoxShape::fromBoxCollider(boxColliderComponent),
                Material::fromRigidBody(rigidBodyComponent),
                dynamicBody
            );
        }
    );

    world.eachComponentEntity<ecs::TransformComponent, ecs::RigidBodyComponent, ecs::CylinderColliderComponent>(
        [&](ecs::Entity entity,
            const ecs::TransformComponent& transformComponent,
            const ecs::RigidBodyComponent& rigidBodyComponent,
            const ecs::CylinderColliderComponent& cylinderColliderComponent) {
            if (world.hasComponent<ecs::StaticRigidBodyComponent>(entity)) [[unlikely]] {
                return;
            }
            DynamicBody dynamicBody =
                DynamicBody::fromTransformAndRigidBody(entity, transformComponent, rigidBodyComponent);
            const float radiusSquared = cylinderColliderComponent.radius * cylinderColliderComponent.radius;
            const float heightSquared = cylinderColliderComponent.height * cylinderColliderComponent.height;
            const float invInertiaAcross = 12.0f * rigidBodyComponent.invMass / (3.0f * radiusSquared + heightSquared);
            const float invInertiaAlong = 2.0f * rigidBodyComponent.invMass / radiusSquared;
            dynamicBody.invInertiaLocal = glm::vec3(invInertiaAcross, invInertiaAlong, invInertiaAcross);
            bodyStorage.addDynamicShape(
                CylinderShape::fromCylinderCollider(cylinderColliderComponent),
                Material::fromRigidBody(rigidBodyComponent),
                dynamicBody
            );
        }
    );

    world.eachComponentEntity<ecs::TransformComponent, ecs::RigidBodyComponent, ecs::EmptyColliderComponent>(
        [&](ecs::Entity entity,
            const ecs::TransformComponent& transformComponent,
            const ecs::RigidBodyComponent& rigidBodyComponent,
            const ecs::EmptyColliderComponent& emptyColliderComponent) {
            if (world.hasComponent<ecs::StaticRigidBodyComponent>(entity)) [[unlikely]] {
                return;
            }
            if (rigidBodyComponent.isStatic()) [[unlikely]] {
                bodyStorage.addStaticBody(StaticBody::fromTransform(entity, transformComponent));
                return;
            }
            DynamicBody dynamicBody =
                DynamicBody::fromTransformAndRigidBody(entity, transformComponent, rigidBodyComponent);
            dynamicBody.invInertiaLocal = emptyColliderComponent.invInertia;
            bodyStorage.addDynamicBody(dynamicBody);
        }
    );

    world.eachComponentEntity<ecs::TransformComponent, ecs::StaticRigidBodyComponent, ecs::SphereColliderComponent>(
        [&](ecs::Entity entity,
            const ecs::TransformComponent& transformComponent,
            const ecs::StaticRigidBodyComponent& staticRigidBodyComponent,
            const ecs::SphereColliderComponent& sphereColliderComponent) {
            bodyStorage.addStaticShape(
                SphereShape::fromSphereCollider(sphereColliderComponent),
                Material::fromStaticRigidBody(staticRigidBodyComponent),
                StaticBody::fromTransform(entity, transformComponent)
            );
        }
    );

    world.eachComponentEntity<ecs::TransformComponent, ecs::StaticRigidBodyComponent, ecs::PlaneColliderComponent>(
        [&](ecs::Entity entity,
            const ecs::TransformComponent& transformComponent,
            const ecs::StaticRigidBodyComponent& staticRigidBodyComponent,
            const ecs::PlaneColliderComponent& planeColliderComponent) {
            bodyStorage.addStaticShape(
                PlaneShape::fromPlaneCollider(planeColliderComponent),
                Material::fromStaticRigidBody(staticRigidBodyComponent),
                StaticBody::fromTransform(entity, transformComponent)
            );
        }
    );

    world.eachComponentEntity<ecs::TransformComponent, ecs::StaticRigidBodyComponent, ecs::BoxColliderComponent>(
        [&](ecs::Entity entity,
            const ecs::TransformComponent& transformComponent,
            const ecs::StaticRigidBodyComponent& staticRigidBodyComponent,
            const ecs::BoxColliderComponent& boxColliderComponent) {
            bodyStorage.addStaticShape(
                BoxShape::fromBoxCollider(boxColliderComponent),
                Material::fromStaticRigidBody(staticRigidBodyComponent),
                StaticBody::fromTransform(entity, transformComponent)
            );
        }
    );

    world.eachComponentEntity<ecs::TransformComponent, ecs::StaticRigidBodyComponent, ecs::CylinderColliderComponent>(
        [&](ecs::Entity entity,
            const ecs::TransformComponent& transformComponent,
            const ecs::StaticRigidBodyComponent& staticRigidBodyComponent,
            const ecs::CylinderColliderComponent& cylinderColliderComponent) {
            bodyStorage.addStaticShape(
                CylinderShape::fromCylinderCollider(cylinderColliderComponent),
                Material::fromStaticRigidBody(staticRigidBodyComponent),
                StaticBody::fromTransform(entity, transformComponent)
            );
        }
    );

    _loadJoints(world, bodyStorage);
}

void WorldSyncEngine::_loadJoints(const vax::ecs::World& world, BodyStorage& bodyStorage) noexcept {
    std::unordered_map<uint32_t, uint32_t> dynamicIndices;
    const auto& dynamicBodies = bodyStorage.getDynamicBodies();
    for (uint32_t i = 0; i < dynamicBodies.size(); ++i) {
        dynamicIndices.emplace(dynamicBodies[i].entity.index, i);
    }
    std::unordered_map<uint32_t, uint32_t> staticIndices;
    const auto& staticBodies = bodyStorage.getStaticBodies();
    for (uint32_t i = 0; i < staticBodies.size(); ++i) {
        staticIndices.emplace(staticBodies[i].entity.index, i);
    }

    world.eachComponentEntity<ecs::RevoluteJointComponent>([&](ecs::Entity entity,
                                                               const ecs::RevoluteJointComponent& jointComponent) {
        const auto child = dynamicIndices.find(entity.index);
        if (child == dynamicIndices.end()) {
            _logger.error("Joint child is not a dynamic body. Entity:", entity.index);
            return;
        }
        const auto dynamicParent = dynamicIndices.find(jointComponent.parent.index);
        if (dynamicParent != dynamicIndices.end()) {
            bodyStorage.addRevoluteJoint(
                RevoluteJoint::fromComponent(entity, jointComponent, dynamicParent->second, child->second, false)
            );
            return;
        }
        const auto staticParent = staticIndices.find(jointComponent.parent.index);
        if (staticParent != staticIndices.end()) {
            bodyStorage.addRevoluteJoint(
                RevoluteJoint::fromComponent(entity, jointComponent, staticParent->second, child->second, true)
            );
            return;
        }
        _logger.error("Joint parent body not found. Entity:", entity.index);
    });
}
