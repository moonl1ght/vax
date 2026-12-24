#include "urdfLoader.h"

#include <filesystem>
#include <urdf_parser/urdf_parser.h>
#include <uuid_v4.h>

#include "paths.h"
#include "prefabSpawner.h"
#include "resourceUtils.h"

using namespace vax;
using namespace vax::droid;

const vax::quat URDF_TO_VAX_ORIENTATION = glm::angleAxis(glm::radians(-90.0f), glm::vec3(1.0f, 0.0f, 0.0f));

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
            logger, modelLoader, resourceManager, prefab, models, drawableModels, linkIndex, mainPath, child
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
    gfx::Prefab prefab;
    prefab.id = config.first;
    prefab.nodes.push_back({.name = config.first});
    _processURDFLink(
        _logger, *_modelLoader, _resourceManager.get(), prefab, models, drawableModels, 0, mainPath, model->getRoot()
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
    return std::nullopt;
}
