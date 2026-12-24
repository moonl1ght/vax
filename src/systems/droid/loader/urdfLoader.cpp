#include "urdfLoader.h"

#include <algorithm>
#include <filesystem>
#include <unordered_map>
#include <urdf_parser/urdf_parser.h>
#include <uuid_v4.h>
#include <variant>

#include "paths.h"
#include "prefabSpawner.h"
#include "resourceUtils.h"

using namespace vax;
using namespace vax::droid;

const vax::quat URDF_TO_VAX_ORIENTATION = glm::angleAxis(glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f));

using LinkCollider = std::variant<
    ecs::EmptyColliderComponent,
    ecs::BoxColliderComponent,
    ecs::SphereColliderComponent,
    ecs::CylinderColliderComponent>;

struct LinkJoint final {
    std::string parentLink;
    ecs::RevoluteJointComponent component;
};

struct LinkBody final {
    ecs::RigidBodyComponent rigidBody;
    LinkCollider collider;
    std::optional<LinkJoint> joint;
};

using LinkBodies = std::unordered_map<std::string, LinkBody>;

vax::vec3 _toVec3(const urdf::Vector3& vector) {
    return {static_cast<float>(vector.x), static_cast<float>(vector.y), static_cast<float>(vector.z)};
}

math::Transform _combine(const math::Transform& parent, const math::Transform& local) {
    return math::Transform(
        parent.getPosition() + parent.getOrientation() * local.getPosition(),
        parent.getOrientation() * local.getOrientation(),
        vax::vec3(1.0f)
    );
}

LinkCollider _loadCollider(const urdf::Link& link) {
    if (link.collision && link.collision->geometry) {
        const auto& geometry = *link.collision->geometry;
        switch (geometry.type) {
        case urdf::Geometry::BOX:
            return ecs::BoxColliderComponent{.size = _toVec3(static_cast<const urdf::Box&>(geometry).dim)};
        case urdf::Geometry::SPHERE:
            return ecs::SphereColliderComponent{
                .radius = static_cast<float>(static_cast<const urdf::Sphere&>(geometry).radius)
            };
        case urdf::Geometry::CYLINDER: {
            const auto& cylinder = static_cast<const urdf::Cylinder&>(geometry);
            return ecs::CylinderColliderComponent{
                .radius = static_cast<float>(cylinder.radius),
                .height = static_cast<float>(cylinder.length),
            };
        }
        default:
            break;
        }
    }
    const auto& inertial = *link.inertial;
    return ecs::EmptyColliderComponent{
        .invInertia = 1.0f / vax::vec3(inertial.ixx, inertial.iyy, inertial.izz),
    };
}

ecs::RigidBodyComponent _loadRigidBody(const scene::AgentConfig& config, const urdf::Link& link) {
    ecs::RigidBodyComponent rigidBody{.invMass = static_cast<float>(1.0 / link.inertial->mass)};
    const auto friction = std::ranges::find(config.linkFrictions, link.name, &scene::LinkFrictionConfig::linkName);
    if (friction != config.linkFrictions.end()) {
        rigidBody.staticFriction = friction->staticFriction;
        rigidBody.dynamicFriction = friction->dynamicFriction;
    }
    return rigidBody;
}

LinkJoint
_loadRevoluteJoint(const scene::AgentConfig& config, const urdf::Joint& joint, const math::Transform& localTransform) {
    const vax::vec3 axis = glm::normalize(_toVec3(joint.axis));
    LinkJoint result{
        .parentLink = joint.parent_link_name,
        .component = {
        .parentAnchor = localTransform.getPosition(),
        .parentAxis = localTransform.getOrientation() * axis,
        .childAxis = axis,
        },
    };
    if (joint.limits && std::ranges::contains(config.motors, joint.name, &scene::MotorConfig::jointName)) {
        result.component.maxTorque = static_cast<float>(joint.limits->effort);
    }
    return result;
}

void _addPhysicsComponents(ecs::World& world, ecs::Entity root, const LinkBodies& bodies) {
    std::unordered_map<std::string, ecs::Entity> entities;
    for (ecs::Entity child = world.getComponentFor<ecs::HierarchyComponent>(root)->firstChild; !child.isNull();
         child = world.getComponentFor<ecs::HierarchyComponent>(child)->nextSibling) {
        entities.emplace(world.getComponentFor<ecs::NameComponent>(child)->value, child);
    }

    for (const auto& [linkName, body] : bodies) {
        const ecs::Entity entity = entities.at(linkName);
        world.addComponentFor<ecs::RigidBodyComponent>(entity, body.rigidBody);
        std::visit(
            [&]<typename Collider>(const Collider& collider) { world.addComponentFor<Collider>(entity, collider); },
            body.collider
        );
        if (body.joint) {
            ecs::RevoluteJointComponent joint = body.joint->component;
            joint.parent = entities.at(body.joint->parentLink);
            world.addComponentFor<ecs::RevoluteJointComponent>(entity, joint);
        }
    }
}

std::optional<std::string> _resolveMeshPath(std::string_view mainPath, std::string_view filename) {
    constexpr std::string_view packagePrefix = "package://";
    if (!filename.starts_with(packagePrefix)) {
        return (std::filesystem::path(mainPath) / filename).string();
    }
    filename.remove_prefix(packagePrefix.size());
    const auto separator = filename.find('/');
    if (separator == std::string_view::npos) {
        return std::nullopt;
    }
    const auto packageName = filename.substr(0, separator);
    const auto relativePath = filename.substr(separator + 1);

    std::error_code error;
    auto directory = std::filesystem::absolute(mainPath, error).lexically_normal();
    if (error) {
        return std::nullopt;
    }
    while (directory.has_relative_path()) {
        if (directory.filename() == packageName) {
            return (directory / relativePath).string();
        }
        directory = directory.parent_path();
    }
    return std::nullopt;
}

void _processURDFLink(
    const dev::Logger& logger,
    gfx::ModelLoader& modelLoader,
    rhi::ResourceManager& resourceManager,
    gfx::Prefab& prefab,
    std::unordered_map<std::string, ecs::DrawableModelId>& models,
    std::vector<gfx::DrawableModel>& drawableModels,
    LinkBodies& bodies,
    const scene::AgentConfig& config,
    const math::Transform& parentWorldPose,
    int32_t parentIndex,
    std::string_view mainPath,
    urdf::LinkConstSharedPtr link
) {
    vax::math::Transform localTransform;
    if (link->parent_joint) {
        const auto& pose = link->parent_joint->parent_to_joint_origin_transform;
        localTransform.setPosition({pose.position.x, pose.position.y, pose.position.z});
        double x, y, z, w;
        pose.rotation.getQuaternion(x, y, z, w);
        localTransform.setOrientation(
            {static_cast<float>(w), static_cast<float>(x), static_cast<float>(y), static_cast<float>(z)}
        );
    } else {
        localTransform.setOrientation(URDF_TO_VAX_ORIENTATION);
    }

    const math::Transform worldPose = _combine(parentWorldPose, localTransform);

    if (link->inertial && link->inertial->mass > 0.0) {
        LinkBody body{.rigidBody = _loadRigidBody(config, *link), .collider = _loadCollider(*link)};
        const auto& joint = link->parent_joint;
        if (joint && (joint->type == urdf::Joint::REVOLUTE || joint->type == urdf::Joint::CONTINUOUS) &&
            bodies.contains(joint->parent_link_name)) {
            body.joint = _loadRevoluteJoint(config, *joint, localTransform);
        }
        bodies.emplace(link->name, std::move(body));

        parentIndex = 0;
        localTransform = worldPose;
    }

    auto linkIndex = static_cast<int32_t>(prefab.nodes.size());
    prefab.nodes.push_back({.name = link->name, .localTransform = localTransform, .parentIndex = parentIndex});

    for (size_t i = 0; i < link->visual_array.size(); ++i) {
        const auto& visual = link->visual_array[i];
        if (!visual || !visual->geometry || visual->geometry->type != urdf::Geometry::MESH) {
            continue;
        }
        const auto* mesh = static_cast<const urdf::Mesh*>(visual->geometry.get());
        const auto meshPath = _resolveMeshPath(mainPath, mesh->filename);
        if (!meshPath) {
            logger.error("Failed to resolve URDF mesh path: " + mesh->filename);
            continue;
        }
        auto it = models.find(meshPath.value());
        if (it == models.end()) {
            rhi::MaterialId materialId = rhi::NullMaterialId;
            if (visual->material) {
                PBRMaterial material{
                    .baseColor = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f),
                    .metallicFactor = 1.0f,
                    .roughnessFactor = 1.0f,
                    .normalScale = 1.0f,
                    .occlusionStrength = 1.0f,
                    .emissiveFactorAlphaCutoff = glm::vec4(0.0f, 0.0f, 0.0f, 0.5f),
                };
                material.baseColor =
                    glm::vec4(visual->material->color.r, visual->material->color.g, visual->material->color.b, 1.0f);
                materialId = resourceManager.materialManager().insert(material);
            }
            auto model = modelLoader.loadModel(*meshPath);
            if (model.has_value()) {
                if (materialId != rhi::NullMaterialId) {
                    for (size_t submeshIndex = 0; submeshIndex < model->submeshCount(); ++submeshIndex) {
                        model->submesh(submeshIndex).materialIndex = materialId;
                    }
                }
                auto modelId = static_cast<ecs::DrawableModelId>(drawableModels.size());
                models.insert({meshPath.value(), modelId});
                drawableModels.push_back(std::move(*model));
                prefab.nodes.push_back({
                    .name = link->name + "/visual" + std::to_string(i),
                    .model = modelId,
                    .parentIndex = linkIndex,
                });
            }
        } else {
            prefab.nodes.push_back({
                .name = link->name + "/visual" + std::to_string(i),
                .model = it->second,
                .parentIndex = linkIndex,
            });
        }
    }

    for (const auto& child : link->child_links) {
        _processURDFLink(
            logger,
            modelLoader,
            resourceManager,
            prefab,
            models,
            drawableModels,
            bodies,
            config,
            worldPose,
            linkIndex,
            mainPath,
            child
        );
    }
}

std::optional<Droid> UrdfLoader::load(const scene::AgentConfigWithId& config, ecs::World& world) const noexcept {
    const std::string urdfPath = RES_PATH(config.second.path);
    auto model = urdf::parseURDFFile(urdfPath);
    if (!model) {
        _logger.error("Failed to load URDF model: " + urdfPath);
        return std::nullopt;
    }
    const std::string mainPath = std::filesystem::path(urdfPath).parent_path().string();
    std::unordered_map<std::string, ecs::DrawableModelId> models;
    std::vector<gfx::DrawableModel> drawableModels;

    LinkBodies bodies;
    gfx::Prefab prefab;
    prefab.id = config.first;
    prefab.nodes.push_back({.name = config.first});
    _processURDFLink(
        _logger,
        *_modelLoader,
        _resourceManager.get(),
        prefab,
        models,
        drawableModels,
        bodies,
        config.second,
        math::Transform(),
        0,
        mainPath,
        model->getRoot()
    );
    _assetsLibrary.get().emplacePrefab(std::move(prefab), std::move(drawableModels));
    world.updateDrawableModelsSize(world.getDrawableModelsSize() + models.size());
    auto agentPrefab = _assetsLibrary.get().findPrefab(config.first);
    if (!agentPrefab) {
        _logger.error("Agent prefab not found: " + config.first);
        return std::nullopt;
    }
    gfx::PrefabSpawner::PrefabSpawnInfo spawnInfo = {.rootTransform = glm::mat4(1.0f)};
    ecs::Entity entity = gfx::PrefabSpawner::spawnPrefab(world, *agentPrefab, spawnInfo);
    _addPhysicsComponents(world, entity, bodies);
    return std::nullopt;
}
