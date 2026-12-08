#include "physicsComponentAdder.h"
#include "physicsComponents.h"

using namespace vax;
using namespace vax::physics;

bool PhysicsComponentAdder::addPhysicsComponentsForObject(
    const scene::ObjectConfig& objectConfig, ecs::Entity entity
) noexcept {
    if (!objectConfig.physicsConfig.has_value()) {
        return true;
    }
    if (objectConfig.physicsConfig->isStatic) {
        ecs::StaticRigidBodyComponent staticRigidBodyComponent =
            objectConfig.physicsConfig->getStaticRigidBodyComponent();
        _world.get().addComponentFor<ecs::StaticRigidBodyComponent>(entity, staticRigidBodyComponent);
    } else {
        ecs::RigidBodyComponent rigidBodyComponent = objectConfig.physicsConfig->getRigidBodyComponent();
        _world.get().addComponentFor<ecs::RigidBodyComponent>(entity, rigidBodyComponent);
    }
    switch (objectConfig.physicsConfig->colliderType) {
    case scene::ObjectPhysicsConfig::ColliderType::SPHERE: {
        if (objectConfig.physicsConfig->sphereColliderConfig.has_value()) {
            ecs::SphereColliderComponent sphereColliderComponent =
                objectConfig.physicsConfig->sphereColliderConfig->getSphereColliderComponent();
            _world.get().addComponentFor<ecs::SphereColliderComponent>(entity, sphereColliderComponent);
        } else {
            _logger.error("Sphere collider descriptor is not set for entity: ", objectConfig.id);
            return false;
        }
        break;
    }
    case scene::ObjectPhysicsConfig::ColliderType::PLANE: {
        if (objectConfig.physicsConfig->planeColliderConfig.has_value()) {
            ecs::PlaneColliderComponent planeColliderComponent =
                objectConfig.physicsConfig->planeColliderConfig->getPlaneColliderComponent();
            _world.get().addComponentFor<ecs::PlaneColliderComponent>(entity, planeColliderComponent);
        } else {
            _logger.error("Plane collider descriptor is not set for entity: ", objectConfig.id);
            return false;
        }
        break;
    }
    case scene::ObjectPhysicsConfig::ColliderType::BOX: {
        if (objectConfig.physicsConfig->boxColliderConfig.has_value()) {
            ecs::BoxColliderComponent boxColliderComponent =
                objectConfig.physicsConfig->boxColliderConfig->getBoxColliderComponent();
            _world.get().addComponentFor<ecs::BoxColliderComponent>(entity, boxColliderComponent);
        } else {
            _logger.error("Box collider descriptor is not set for entity: ", objectConfig.id);
            return false;
        }
        break;
    }
    default: {
        _logger.error("Unknown collider type: ", static_cast<int>(objectConfig.physicsConfig->colliderType));
        return false;
    }
    };
    return true;
}
