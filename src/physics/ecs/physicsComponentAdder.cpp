#include "physicsComponentAdder.h"
#include "physicsComponents.h"

using namespace vax;
using namespace vax::physics;

bool PhysicsComponentAdder::addPhysicsComponentsForObject(
    const scene::SceneConfig& sceneConfig, const scene::ObjectConfigWithId& config, ecs::Entity entity
) noexcept {
    if (config.second.physicsBodyId.empty()) {
        return true;
    }
    auto physicsBodyConfig = sceneConfig.physicsBodies.find(config.second.physicsBodyId);
    if (physicsBodyConfig == sceneConfig.physicsBodies.end()) {
        _logger.error("Physics body config not found for object: ", config.first);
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

    switch (config.second.colliderType) {
    case scene::ObjectConfig::ColliderType::Sphere: {
        auto sphereColliderConfig = sceneConfig.colliders.spheres.find(config.second.colliderId);
        if (sphereColliderConfig == sceneConfig.colliders.spheres.end()) {
            _logger.error("Sphere collider config not found for object: ", config.first);
            return false;
        }
        ecs::SphereColliderComponent sphereColliderComponent =
            sphereColliderConfig->second.getSphereColliderComponent();
        _world.get().addComponentFor<ecs::SphereColliderComponent>(entity, sphereColliderComponent);
        break;
    }
    case scene::ObjectConfig::ColliderType::Plane: {
        auto planeColliderConfig = sceneConfig.colliders.planes.find(config.second.colliderId);
        if (planeColliderConfig == sceneConfig.colliders.planes.end()) {
            _logger.error("Plane collider config not found for object: ", config.first);
            return false;
        }
        ecs::PlaneColliderComponent planeColliderComponent = planeColliderConfig->second.getPlaneColliderComponent();
        _world.get().addComponentFor<ecs::PlaneColliderComponent>(entity, planeColliderComponent);
        break;
    }
    case scene::ObjectConfig::ColliderType::Box: {
        auto boxColliderConfig = sceneConfig.colliders.boxes.find(config.second.colliderId);
        if (boxColliderConfig == sceneConfig.colliders.boxes.end()) {
            _logger.error("Box collider config not found for object: ", config.first);
            return false;
        }
        ecs::BoxColliderComponent boxColliderComponent = boxColliderConfig->second.getBoxColliderComponent();
        _world.get().addComponentFor<ecs::BoxColliderComponent>(entity, boxColliderComponent);
        break;
    }
    case scene::ObjectConfig::ColliderType::Cylinder: {
        auto cylinderColliderConfig = sceneConfig.colliders.cylinders.find(config.second.colliderId);
        if (cylinderColliderConfig == sceneConfig.colliders.cylinders.end()) {
            _logger.error("Cylinder collider config not found for object: ", config.first);
            return false;
        }
        ecs::CylinderColliderComponent cylinderColliderComponent =
            cylinderColliderConfig->second.getCylinderColliderComponent();
        _world.get().addComponentFor<ecs::CylinderColliderComponent>(entity, cylinderColliderComponent);
        break;
    }
    default: {
        _logger.error("Unknown collider type: ", static_cast<int>(config.second.colliderType));
        return false;
    }
    };
    _objectEntities[config.first].push_back(entity);
    return true;
}

void PhysicsComponentAdder::addJointComponents(
    const scene::SceneConfig& sceneConfig, const scene::ObjectConfigWithId& config
) noexcept {
    if (config.second.jointType == scene::ObjectConfig::JointType::None) {
        return;
    }
    auto parents = _objectEntities.find(config.second.parentObjectId);
    auto children = _objectEntities.find(config.first);
    if (parents == _objectEntities.end() || children == _objectEntities.end()) {
        _logger.error("Joint parent or child not found for object: ", config.first);
        return;
    }
    if (parents->second.size() != 1) {
        _logger.error("Joint parent must have exactly one instance, object: ", config.first);
        return;
    }

    const ecs::Entity parentEntity = parents->second.front();
    for (const ecs::Entity childEntity : children->second) {
        switch (config.second.jointType) {
        case scene::ObjectConfig::JointType::Revolute:
            _addRevoluteJoint(sceneConfig, config, childEntity, parentEntity);
            break;
        default:
            _logger.warning("Joint type is not supported yet, object: ", config.first);
            break;
        }
    }
}

bool PhysicsComponentAdder::_addRevoluteJoint(
    const scene::SceneConfig& sceneConfig,
    const scene::ObjectConfigWithId& config,
    ecs::Entity child,
    ecs::Entity parent
) noexcept {
    auto jointConfig = sceneConfig.joints.revolutes.find(config.second.jointId);
    if (jointConfig == sceneConfig.joints.revolutes.end()) {
        _logger.error("Revolute joint config not found for object: ", config.first);
        return false;
    }
    const float axisLength = glm::length(jointConfig->second.axis);
    if (axisLength < _epsilon) {
        _logger.error("Revolute joint axis is zero for object: ", config.first);
        return false;
    }

    auto& world = _world.get();
    if (!world.hasComponent<ecs::RigidBodyComponent>(child)) {
        _logger.error("Joint child must be a dynamic body, object: ", config.first);
        return false;
    }
    if (!world.hasComponent<ecs::RigidBodyComponent>(parent) &&
        !world.hasComponent<ecs::StaticRigidBodyComponent>(parent)) {
        _logger.error("Joint parent ", config.second.parentObjectId, " has no physics body, object: ", config.first);
        return false;
    }
    const auto* childTransform = world.getComponentFor<ecs::TransformComponent>(child);
    const auto* parentTransform = world.getComponentFor<ecs::TransformComponent>(parent);
    if (childTransform == nullptr || parentTransform == nullptr) [[unlikely]] {
        _logger.error("Joint bodies must have transforms, object: ", config.first);
        return false;
    }

    const auto& childPose = childTransform->transform;
    const auto& parentPose = parentTransform->transform;
    const vax::quat worldToParent = glm::conjugate(parentPose.getOrientation());
    const glm::vec3 childAxis = jointConfig->second.axis / axisLength;

    ecs::RevoluteJointComponent revoluteJointComponent{
        .parent = parent,
        .parentAnchor = worldToParent * (childPose.getPosition() - parentPose.getPosition()),
        .childAnchor = glm::vec3(0.0f),
        .parentAxis = worldToParent * (childPose.getOrientation() * childAxis),
        .childAxis = childAxis,
        .targetSpeed = jointConfig->second.targetSpeed,
        .maxTorque = jointConfig->second.maxTorque,
    };
    world.addComponentFor<ecs::RevoluteJointComponent>(child, revoluteJointComponent);
    return true;
}
