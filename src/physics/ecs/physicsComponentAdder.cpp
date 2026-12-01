#include "physicsComponentAdder.h"
#include "physicsComponents.h"

using namespace vax;
using namespace vax::physics;

bool PhysicsComponentAdder::addPhysicsComponentsForEntity(
    const scene::PrefabConfig& prefabConfig, ecs::Entity entity
) noexcept {
    if (!prefabConfig.physicsDescriptor.has_value()) {
        return true;
    }
    if (prefabConfig.physicsDescriptor->isStatic) {
        ecs::StaticRigidBodyComponent staticRigidBodyComponent =
            prefabConfig.physicsDescriptor->getStaticRigidBodyComponent();
        _world.get().addCoreComponentFor<ecs::StaticRigidBodyComponent>(entity, staticRigidBodyComponent);
    } else {
        ecs::RigidBodyComponent rigidBodyComponent = prefabConfig.physicsDescriptor->getRigidBodyComponent();
        _world.get().addCoreComponentFor<ecs::RigidBodyComponent>(entity, rigidBodyComponent);
    }
    switch (prefabConfig.physicsDescriptor->colliderType) {
    case scene::PhysicsObjectConfig::ColliderType::SPHERE: {
        if (prefabConfig.physicsDescriptor->sphereColliderDescriptor.has_value()) {
            ecs::SphereColliderComponent sphereColliderComponent =
                prefabConfig.physicsDescriptor->sphereColliderDescriptor->getSphereColliderComponent();
            _world.get().addCoreComponentFor<ecs::SphereColliderComponent>(entity, sphereColliderComponent);
        } else {
            _logger.error("Sphere collider descriptor is not set for entity: ", prefabConfig.id);
            return false;
        }
        break;
    }
    case scene::PhysicsObjectConfig::ColliderType::PLANE: {
        if (prefabConfig.physicsDescriptor->planeColliderDescriptor.has_value()) {
            ecs::PlaneColliderComponent planeColliderComponent =
                prefabConfig.physicsDescriptor->planeColliderDescriptor->getPlaneColliderComponent();
            _world.get().addCoreComponentFor<ecs::PlaneColliderComponent>(entity, planeColliderComponent);
        } else {
            _logger.error("Plane collider descriptor is not set for entity: ", prefabConfig.id);
            return false;
        }
        break;
    default: {
        _logger.error("Unknown collider type: ", static_cast<int>(prefabConfig.physicsDescriptor->colliderType));
        return false;
    }
    }
    };
    return true;
}
