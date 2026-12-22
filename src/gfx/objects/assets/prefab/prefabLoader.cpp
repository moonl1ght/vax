#include "prefabLoader.h"
#include "drawableModel.h"
#include "resourceUtils.h"
#include "textureGenerator.h"
#include <uuid_v4.h>

using namespace vax;
using namespace vax::gfx;
using namespace vax::rhi;

std::optional<std::pair<Prefab, std::vector<DrawableModel>>>
PrefabLoader::loadPrefab(const scene::PrefabConfigWithId& config) {
    switch (config.second.prefabType) {
    case scene::PrefabConfig::PrefabType::PRESET:
        return _loadPrimitivePrefab(config);
    case scene::PrefabConfig::PrefabType::ASSET:
        return _loadAssetPrefab(config);
    default:
        _logger.error("Unsupported prefab type: " + std::to_string(static_cast<int>(config.second.prefabType)));
        return std::nullopt;
    }
}

std::optional<std::pair<Prefab, std::vector<DrawableModel>>>
PrefabLoader::_loadPrimitivePrefab(const scene::PrefabConfigWithId& config) {
    auto primitiveConfig = config.second.primitiveConfig;
    if (!primitiveConfig) {
        _logger.error("Primitive descriptor is null");
        return std::nullopt;
    }
    std::vector<DrawableModel> models;
    PBRMaterial material;
    auto materialConfig = primitiveConfig->materialConfig;
    material.baseColor = primitiveConfig->color;
    material.baseColorTextureIndex = NO_TEXTURE_FLAG;
    material.metallicFactor = 0.0f;
    material.roughnessFactor = 1.0f;
    if (materialConfig && materialConfig->textureConfig.generatedTextureConfig) {

        auto textureGenerator = TextureGenerator(*_textureLoader);
        auto texture = textureGenerator.generateCheckerboardTexture(materialConfig->textureConfig.name, 512, 512, 64);
        if (texture) {
            _textureGpuUploader.get().addTexture(texture.get());
            material.baseColorTextureIndex = texture->sampledShaderHandle().index;
            _resourceManager.get().textureLibrary().addTexture(std::move(texture));
        }
    }
    switch (primitiveConfig->primitiveType) {
    case scene::PrefabConfig::PrimitiveType::CUBE: {
        auto cube = std::get<scene::PrefabConfig::CubePrimitiveConfig>(primitiveConfig->getShapeDescriptor());
        models.push_back(
            std::move(_primitivesBuilder->createCube(cube.width, cube.height, cube.depth, material).value())
        );
        break;
    }
    case scene::PrefabConfig::PrimitiveType::PLANE: {
        auto plane = std::get<scene::PrefabConfig::PlanePrimitiveConfig>(primitiveConfig->getShapeDescriptor());
        models.push_back(std::move(_primitivesBuilder->createPlane(plane.width, plane.height, material).value()));
        break;
    }
    case scene::PrefabConfig::PrimitiveType::SPHERE: {
        auto sphere = std::get<scene::PrefabConfig::SpherePrimitiveConfig>(primitiveConfig->getShapeDescriptor());
        models.push_back(
            std::move(_primitivesBuilder->createSphere(sphere.radius, sphere.segments, sphere.rings, material).value())
        );
        break;
    }
    case scene::PrefabConfig::PrimitiveType::ICOSPHERE: {
        auto icosphere = std::get<scene::PrefabConfig::IcospherePrimitiveConfig>(primitiveConfig->getShapeDescriptor());
        models.push_back(
            std::move(_primitivesBuilder->createIcosphere(icosphere.radius, icosphere.subdivisions, material).value())
        );
        break;
    }
    case scene::PrefabConfig::PrimitiveType::CYLINDER: {
        auto cylinder = std::get<scene::PrefabConfig::CylinderPrimitiveConfig>(primitiveConfig->getShapeDescriptor());
        models.push_back(
            std::move(_primitivesBuilder->createCylinder(cylinder.radius, cylinder.height, cylinder.segments, material)
                          .value())
        );
        break;
    }
    default:
        _logger.error(
            "Unsupported primitive type: " + std::to_string(static_cast<int>(primitiveConfig->primitiveType))
        );
        return std::nullopt;
    }
    if (models.empty()) {
        _logger.error("Failed to create primitive");
        return std::nullopt;
    }
    Prefab prefab{
        .id = config.first,
        .nodes = {{.name = config.first, .model = 0}},
    };
    return std::optional<std::pair<Prefab, std::vector<DrawableModel>>>(
        std::in_place, std::make_pair(std::move(prefab), std::move(models))
    );
}

std::optional<std::pair<Prefab, std::vector<DrawableModel>>>
PrefabLoader::_loadAssetPrefab(const scene::PrefabConfigWithId& config) {
    switch (config.second.assetConfig->getAssetExtension()) {
    case scene::PrefabConfig::AssetExtension::GLB:
        return _loadGLBPrefab(config);
    default:
        _logger.error(
            "Unsupported asset extension: " +
            std::to_string(static_cast<int>(config.second.assetConfig->getAssetExtension()))
        );
        return std::nullopt;
    }
}

std::optional<std::pair<Prefab, std::vector<DrawableModel>>>
PrefabLoader::_loadGLBPrefab(const scene::PrefabConfigWithId& config) {
    if (!config.second.assetConfig) {
        _logger.error("Asset descriptor is null");
        return std::nullopt;
    }
    auto model = _modelLoader->loadModel(config.second.assetConfig->path);
    if (!model.has_value()) {
        _logger.error("Failed to load GLB model: " + config.second.assetConfig->path);
        return std::nullopt;
    }
    std::vector<DrawableModel> models;
    models.push_back(std::move(*model));
    Prefab prefab{
        .id = config.first,
        .nodes = {{.name = config.first, .model = 0}},
    };
    return std::optional<std::pair<Prefab, std::vector<DrawableModel>>>(
        std::in_place, std::make_pair(std::move(prefab), std::move(models))
    );
}
