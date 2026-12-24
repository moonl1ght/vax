#include "sceneLoader.h"
#include "paths.h"
#include "physicsComponentAdder.h"
#include "prefabSpawner.h"
#include <fstream>
#include <nlohmann/json.hpp>
#include <utility>

using namespace vax;
using namespace vax::scene;

void SceneLoader::asyncLoadScene(const std::string& path, LoadingCallback callback) {
    _isCancelRequested.store(false);
    _loadThread.start([this, path, callback]() {
        if (_isCancelRequested.load()) {
            _deliver(callback, std::nullopt);
            return;
        }
        auto config = _loadSceneConfig(path);
        if (!config.has_value()) {
            _logger.error("Failed to load scene config: ", path);
            _deliver(callback, std::nullopt);
            return;
        }
        _loadInBackground(config.value(), callback);
    });
}

void SceneLoader::asyncLoadScene(const scene::SceneConfig& config, LoadingCallback callback) {
    _isCancelRequested.store(false);
    _loadThread.start([this, config, callback]() { _loadInBackground(config, callback); });
}

void SceneLoader::_loadInBackground(const scene::SceneConfig& config, LoadingCallback callback) {
    if (_isCancelRequested.load()) {
        _logger.info("Scene loading cancelled");
        _deliver(callback, std::nullopt);
        return;
    }

    auto assetsLibrary = _loadAssetsLibrary(config);

    auto textureLoader = rhi::TextureLoader(*_vkEngine.get().device, _pipelineManager.get().descriptorRegistry());
    _resourceManager.get().environmentMap().load(
        {
        .textures =
            {
            {gfx::EnvironmentMap::TextureType::BRDFLUT, RES_PATH("brdf/brdfLUT.ktx")},
            {gfx::EnvironmentMap::TextureType::EnvMapIrradiance, RES_PATH("brdf/irradiance.ktx")},
            {gfx::EnvironmentMap::TextureType::EnvMap, RES_PATH("brdf/prefilter.ktx")},
            },
        },
        _resourceManager.get().samplerManager(),
        _resourceManager.get().textureLibrary(),
        textureLoader,
        *_textureGpuUploader
    );

    LoadingResult result;
    result.simulationScene = _buildSimulationScene(config, *assetsLibrary);
    result.editorScene = _buildEditorScene(config, *assetsLibrary);
    result.assetsLibrary = std::move(assetsLibrary);

    _mainThreadRunner.get().runOnThread([this, callback = std::move(callback), result = std::move(result)]() mutable {
        if (_isCancelRequested.load()) {
            _logger.debug("Scene loading cancelled");
            _textureGpuUploader->resetAllTexturesStagingBuffers();
            callback(std::nullopt);
            return;
        }
        _uploadPendingTextures();
        callback(std::move(result));
    });
}

std::shared_ptr<gfx::AssetsLibrary> SceneLoader::_loadAssetsLibrary(const scene::SceneConfig& config) {
    _resourceManager.get().load(_drawableInstances);

    auto assetsLibrary = std::make_shared<gfx::AssetsLibrary>(
        *_vkEngine.get().device,
        _drawableInstances,
        _resourceManager.get(),
        *_textureGpuUploader,
        _pipelineManager.get().descriptorRegistry()
    );

    std::vector<scene::PrefabConfigWithId> prefabConfigs;
    prefabConfigs.reserve(config.objects.size() + 1);

    scene::PrefabConfig gizmoConfig = {
        .prefabType = scene::PrefabConfig::PrefabType::ASSET,
        .assetConfig = scene::PrefabConfig::AssetConfig{
        .path = config.editorConfig.value().gizmoConfig.gizmoModelPath,
        },
    };

    prefabConfigs.push_back(std::make_pair("gizmo", gizmoConfig));

    for (const auto& [id, object] : config.objects) {
        auto prefabConfig = config.prefabs.find(object.prefabId);
        if (prefabConfig == config.prefabs.end()) {
            _logger.warning("Prefab not found: ", object.prefabId);
            continue;
        }
        prefabConfigs.push_back(std::make_pair(object.prefabId, prefabConfig->second));
    }
    assetsLibrary->preload(prefabConfigs);

    return assetsLibrary;
}

std::unique_ptr<SimulationScene>
SceneLoader::_buildSimulationScene(const scene::SceneConfig& config, gfx::AssetsLibrary& assetsLibrary) {
    auto world = std::make_unique<ecs::World>();
    world->updateDrawableModelsSize(assetsLibrary.drawableModelCount());
    uint32_t envEntityTypeIndex = 0;
    physics::PhysicsComponentAdder physicsComponentAdder(*world.get());
    for (const auto& [id, object] : config.objects) {
        const gfx::Prefab* prefab = assetsLibrary.findPrefab(object.prefabId);
        if (prefab == nullptr) {
            _logger.warning("Prefab not found: ", object.prefabId);
            continue;
        }
        auto numberOfInstances = object.instanceConfigs.size();
        for (uint32_t instanceIndex = 0; instanceIndex < numberOfInstances; ++instanceIndex) {
            gfx::PrefabSpawner::PrefabSpawnInfo spawnInfo = {
                .rootTransform = object.getTransformForInstance(instanceIndex)
            };
            ecs::Entity entity = gfx::PrefabSpawner::spawnPrefab(*world, *prefab, spawnInfo);
            physicsComponentAdder.addPhysicsComponentsForObject(config, std::make_pair(id, object), entity);
            ++envEntityTypeIndex;
        }
    }
    for (const auto& [id, object] : config.objects) {
        physicsComponentAdder.addJointComponents(config, std::make_pair(id, object));
    }

    _urdfLoader = std::make_unique<droid::UrdfLoader>(
        *_vkEngine.get().device,
        _resourceManager.get(),
        *_textureGpuUploader,
        _pipelineManager.get().descriptorRegistry(),
        assetsLibrary
    );

    for (const auto& [id, object] : config.agents) {
        if (object.format == scene::AgentConfig::Format::URDF) {
            _urdfLoader->load(std::make_pair(id, object), *world);
        } else {
            _logger.warning("Unsupported agent asset type: ", static_cast<int>(object.format));
        }
    }

    return std::make_unique<SimulationScene>(std::move(world));
}

std::unique_ptr<EditorScene>
SceneLoader::_buildEditorScene(const scene::SceneConfig& config, const gfx::AssetsLibrary& assetsLibrary) {
    if (!config.editorConfig.has_value()) {
        _logger.error("Editor config not found in scene config!");
        return nullptr;
    }
    const auto& editorConfig = config.editorConfig.value();
    auto gizmoCamera = gfx::Camera();
    constexpr float gizmoCameraDistance = 10.0f;
    gizmoCamera.setPosition(glm::normalize(editorConfig.cameraConfig.position) * gizmoCameraDistance);
    gizmoCamera.setProjection(gfx::Camera::Projection::orthographic);
    gizmoCamera.setViewSize(editorConfig.gizmoConfig.cameraViewSize);
    gizmoCamera.setViewPortSize(vax::math::SizeUI(256, 256));

    auto gizmoWorld = std::make_unique<ecs::World>();
    gizmoWorld->updateDrawableModelsSize(assetsLibrary.drawableModelCount());
    ecs::Entity gizmoEntity;

    if (const gfx::Prefab* gizmoPrefab = assetsLibrary.findPrefab("gizmo")) {
        gizmoEntity = gfx::PrefabSpawner::spawnPrefab(*gizmoWorld, *gizmoPrefab, {});
        gizmoWorld->addComponentFor<ecs::GizmoComponent>(gizmoEntity);
    }

    auto gizmo = std::make_unique<scene::Gizmo>(std::move(gizmoWorld), gizmoEntity, gizmoCamera);
    auto sceneUBO = std::make_unique<scene::SceneUBO>(*_vkEngine.get().device, _resourceManager.get(), _framesInFlight);
    if (!sceneUBO->load()) {
        _logger.error("Failed to load scene UBO!");
        return nullptr;
    }
    for (uint32_t i = 0; i < _framesInFlight; ++i) {
        sceneUBO->writeIntoUBODescriptorSet(_vkEngine.get().pipelineManager->uboDescriptorSet(i));
    }

    auto mainCamera = editorConfig.cameraConfig.getCamera();

    return std::make_unique<scene::EditorScene>(std::move(gizmo), std::move(sceneUBO), mainCamera);
}

void SceneLoader::_uploadPendingTextures() {
    auto& loadQueue = _vkEngine.get().queueManager->getMainGraphicsQueue();
    auto loadCommandBuffer = _vkEngine.get().commandManager->createSingleTimeCommandBuffer();

    loadCommandBuffer.begin();
    _textureGpuUploader->uploadTextures(loadCommandBuffer);
    loadCommandBuffer.end();
    loadCommandBuffer.submitAndWait(loadQueue);

    _textureGpuUploader->resetAllTexturesStagingBuffers();
}

void SceneLoader::_deliver(LoadingCallback callback, std::optional<LoadingResult> result) {
    _mainThreadRunner.get().runOnThread([callback = std::move(callback), result = std::move(result)]() mutable {
        callback(std::move(result));
    });
}

std::optional<scene::SceneConfig> SceneLoader::_loadSceneConfig(const std::string& path) {
    std::ifstream file(path);
    if (!file.is_open()) {
        return std::nullopt;
    }
    try {
        nlohmann::json json;
        file >> json;
        return json.get<scene::SceneConfig>();
    } catch (const nlohmann::json::exception& e) {
        _logger.error("Failed to parse scene config ", path, ": ", e.what());
        return std::nullopt;
    }
}