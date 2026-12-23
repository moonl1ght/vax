#pragma once

#include "drawableModel.h"
#include "logger.h"
#include "modelLoader.h"
#include "prefab.h"
#include "prefabConfig.h"
#include "prefabLoader.h"
#include "resourceManager.h"

namespace vax::gfx {
class AssetsLibrary {
  public:
    friend class ModelLoader;

    explicit AssetsLibrary(
        const vax::rhi::Device& device,
        uint32_t maxDrawableInstances,
        vax::rhi::ResourceManager& resourceManager,
        vax::rhi::TextureGpuUploader& textureGpuUploader,
        vax::rhi::DescriptorRegistry& descriptorRegistry
    )
        : _resourceManager(resourceManager)
        , _maxDrawableInstances(maxDrawableInstances) {
        _prefabLoader =
            std::make_unique<vax::gfx::PrefabLoader>(device, resourceManager, textureGpuUploader, descriptorRegistry);
        _drawableModels.reserve(_maxDrawableInstances);
    };

    ~AssetsLibrary() {};

    AssetsLibrary(const AssetsLibrary& other) = delete;
    AssetsLibrary& operator=(const AssetsLibrary& other) = delete;
    AssetsLibrary(AssetsLibrary&& other) noexcept = delete;
    AssetsLibrary& operator=(AssetsLibrary&& other) noexcept = delete;

    void preload(const std::vector<scene::PrefabConfigWithId>& prefabConfigs);

    void emplacePrefab(gfx::Prefab&& prefab, std::vector<gfx::DrawableModel>&& models) noexcept;

    std::vector<std::string> getDrawableNodeIds() const;

    const Prefab* findPrefab(const std::string& id) const {
        return _prefabs.find(id) != _prefabs.end() ? &_prefabs.at(id) : nullptr;
    }

    DrawableModel& drawableModel(vax::ecs::DrawableModelId id) { return _drawableModels[id]; }

    const DrawableModel& drawableModel(vax::ecs::DrawableModelId id) const { return _drawableModels[id]; }

    size_t drawableModelCount() const { return _drawableModels.size(); }

    const std::unordered_map<std::string, vax::gfx::Prefab>& getPrefabs() const { return _prefabs; }

  private:
    dev::Logger _logger = dev::Logger("AssetsLibrary");
    const uint32_t _maxDrawableInstances;

    std::reference_wrapper<vax::rhi::ResourceManager> _resourceManager;

    std::unique_ptr<vax::gfx::PrefabLoader> _prefabLoader;

    std::unordered_map<std::string, vax::gfx::Prefab> _prefabs;

    std::vector<vax::gfx::DrawableModel> _drawableModels;
};
} // namespace vax::gfx