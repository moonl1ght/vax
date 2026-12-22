#include "urdfLoader.h"
#include <urdf_parser/urdf_parser.h>
#include <uuid_v4.h>

using namespace vax;
using namespace vax::droid;

// void _processURDFLink(
//     ModelLoader& modelsLoader,
//     ResourceManager& resourceManager,
//     Prefab& prefab,
//     std::vector<DrawableModel>& models,
//     int32_t parentIndex,
//     std::string_view mainPath,
//     urdf::LinkConstSharedPtr link
// ) {
//     vax::math::Transform localTransform;
//     if (link->parent_joint) {
//         const auto& pose = link->parent_joint->parent_to_joint_origin_transform;
//         localTransform.setPosition({pose.position.x, pose.position.y, pose.position.z});
//         double x, y, z, w;
//         pose.rotation.getQuaternion(x, y, z, w);
//         localTransform.setOrientation(
//             {static_cast<float>(w), static_cast<float>(x), static_cast<float>(y), static_cast<float>(z)}
//         );
//     }

//     auto linkIndex = static_cast<int32_t>(prefab.nodes.size());
//     prefab.nodes.push_back({.name = link->name, .localTransform = localTransform, .parentIndex = parentIndex});

//     for (size_t i = 0; i < link->visual_array.size(); ++i) {
//         const auto& visual = link->visual_array[i];
//         if (!visual || !visual->geometry || visual->geometry->type != urdf::Geometry::MESH) {
//             continue;
//         }
//         MaterialId materialId = NO_MATERIAL_INDEX;
//         if (visual->material) {
//             PBRMaterial material{
//                 .baseColor = glm::vec4(1.0f, 1.0f, 1.0f, 1.0f),
//                 .metallicFactor = 1.0f,
//                 .roughnessFactor = 1.0f,
//                 .normalScale = 1.0f,
//                 .occlusionStrength = 1.0f,
//                 .emissiveFactorAlphaCutoff = glm::vec4(0.0f, 0.0f, 0.0f, 0.5f),
//             };
//             material.baseColor =
//                 glm::vec4(visual->material->color.r, visual->material->color.g, visual->material->color.b, 1.0f);
//             materialId = resourceManager.materialManager().insert(material);
//         }
//         const auto* mesh = static_cast<const urdf::Mesh*>(visual->geometry.get());
//         auto model = modelsLoader.loadModel(std::string(mainPath) + "/" + mesh->filename);
//         if (model.has_value()) {
//             for (size_t submeshIndex = 0; submeshIndex < model->submeshCount(); ++submeshIndex) {
//                 model->submesh(submeshIndex).materialIndex = materialId;
//             }
//             auto modelId = models.size();
//             models.push_back(std::move(*model));
//             prefab.nodes.push_back({
//                 .name = link->name + "/visual" + std::to_string(i),
//                 .model = modelId,
//                 .parentIndex = linkIndex,
//             });
//         }
//     }

//     for (const auto& child : link->child_links) {
//         _processURDFLink(modelsLoader, resourceManager, prefab, models, linkIndex, mainPath, child);
//     }
// }

std::optional<UrdfLoader::UrdfAgent> UrdfLoader::load(const scene::AgentConfig& config) const noexcept {
    // if (!config.second.assetConfig) {
    //     _logger.error("Asset descriptor is null");
    //     return std::nullopt;
    // }
    // auto path = config.second.assetConfig->path;
    // auto model = urdf::parseURDFFile(path);
    // if (!model) {
    //     _logger.error("Failed to load URDF model: " + path);
    //     return std::nullopt;
    // }
    // auto mainPath = config.second.assetConfig->getMainPath();
    // std::vector<DrawableModel> models;
    // Prefab prefab;
    // prefab.id = config.first;
    // _processURDFLink(*_modelLoader, _resourceManager.get(), prefab, models, -1, mainPath, model->getRoot());
    // return std::optional<std::pair<Prefab, std::vector<DrawableModel>>>(
    //     std::in_place, std::make_pair(std::move(prefab), std::move(models))
    // );
    return std::nullopt;
}
