#include "assetsLibrary.h"

using namespace vax::gfx;
using namespace vax::rhi;
using namespace vax;

void AssetsLibrary::preload(const std::vector<scene::PrefabConfigWithId>& prefabConfigs) {
    for (const auto& config : prefabConfigs) {
        if (_prefabs.contains(config.first)) {
            continue;
        }
        auto prefabResult = _prefabLoader->loadPrefab(config);
        if (!prefabResult.has_value()) {
            _logger.error("Failed to load prefab: ", config.first);
            continue;
        }
        auto& [prefab, models] = *prefabResult;
        auto baseModelId = static_cast<vax::ecs::DrawableModelId>(_drawableModels.size());
        for (auto& model : models) {
            _drawableModels.push_back(std::move(model));
        }
        for (auto& node : prefab.nodes) {
            if (node.model.has_value()) {
                *node.model += baseModelId;
            }
        }
        prefab.id = config.first;
        _prefabs.emplace(config.first, std::move(prefab));
    }
}

void AssetsLibrary::emplacePrefab(gfx::Prefab&& prefab, std::vector<gfx::DrawableModel>&& models) noexcept {
    auto baseModelId = static_cast<vax::ecs::DrawableModelId>(_drawableModels.size());
    for (auto& model : models) {
        _drawableModels.push_back(std::move(model));
    }
    for (auto& node : prefab.nodes) {
        if (node.model.has_value()) {
            *node.model += baseModelId;
        }
    }
    _prefabs.emplace(prefab.id, std::move(prefab));
}