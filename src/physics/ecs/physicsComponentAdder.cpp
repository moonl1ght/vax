#include "physicsComponentAdder.h"
#include "physicsComponents.h"

using namespace vax;
using namespace vax::physics;

bool PhysicsComponentAdder::addPhysicsComponentsForObject(
    const scene::SceneConfig& sceneConfig, const scene::ObjectConfig& objectConfig, ecs::Entity entity
) noexcept {
    if (objectConfig.physicsBodyId.empty()) {
        return true;
    }
    auto physicsBodyConfig = sceneConfig.physicsBodies.find(objectConfig.physicsBodyId);
    if (physicsBodyConfig == sceneConfig.physicsBodies.end()) {
        _logger.error("Physics body config not found for object: ", objectConfig.id);
        return false;
    }

    if (physicsBodyConfig->second.isStatic) {
        ecs::StaticRigidBodyComponent staticRigidBodyComponent =
            physicsBodyConfig->second.getStaticRigidBodyComponent();
        _world.get().addComponentFor<ecs::StaticRigidBodyComponent>(entity, staticRigidBodyComponent);
    } else {
        ecs::RigidBodyComponent rigidBodyComponent = physicsBodyConfig->second.getRigidBodyComponent();
        _world.get().addComponentFor<ecs::RigidBodyComponent>(entity, rigidBodyComponent);
    }

    switch (objectConfig.colliderType) {
    case scene::ObjectConfig::ColliderType::Sphere: {
        auto sphereColliderConfig = sceneConfig.colliders.spheres.find(objectConfig.colliderId);
        if (sphereColliderConfig == sceneConfig.colliders.spheres.end()) {
            _logger.error("Sphere collider config not found for object: ", objectConfig.id);
            return false;
        }
        ecs::SphereColliderComponent sphereColliderComponent =
            sphereColliderConfig->second.getSphereColliderComponent();
        _world.get().addComponentFor<ecs::SphereColliderComponent>(entity, sphereColliderComponent);
        break;
    }
    case scene::ObjectConfig::ColliderType::Plane: {
        auto planeColliderConfig = sceneConfig.colliders.planes.find(objectConfig.colliderId);
        if (planeColliderConfig == sceneConfig.colliders.planes.end()) {
            _logger.error("Plane collider config not found for object: ", objectConfig.id);
            return false;
        }
        ecs::PlaneColliderComponent planeColliderComponent = planeColliderConfig->second.getPlaneColliderComponent();
        _world.get().addComponentFor<ecs::PlaneColliderComponent>(entity, planeColliderComponent);
        break;
    }
    case scene::ObjectConfig::ColliderType::Box: {
        auto boxColliderConfig = sceneConfig.colliders.boxes.find(objectConfig.colliderId);
        if (boxColliderConfig == sceneConfig.colliders.boxes.end()) {
            _logger.error("Box collider config not found for object: ", objectConfig.id);
            return false;
        }
        ecs::BoxColliderComponent boxColliderComponent = boxColliderConfig->second.getBoxColliderComponent();
        _world.get().addComponentFor<ecs::BoxColliderComponent>(entity, boxColliderComponent);
        break;
    }
    case scene::ObjectConfig::ColliderType::Cylinder: {
        auto cylinderColliderConfig = sceneConfig.colliders.cylinders.find(objectConfig.colliderId);
        if (cylinderColliderConfig == sceneConfig.colliders.cylinders.end()) {
            _logger.error("Cylinder collider config not found for object: ", objectConfig.id);
            return false;
        }
        ecs::CylinderColliderComponent cylinderColliderComponent =
            cylinderColliderConfig->second.getCylinderColliderComponent();
        _world.get().addComponentFor<ecs::CylinderColliderComponent>(entity, cylinderColliderComponent);
        break;
    }
    default: {
        _logger.error("Unknown collider type: ", static_cast<int>(objectConfig.colliderType));
        return false;
    }
    };
    return true;
}
