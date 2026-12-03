#include "drawAssembler.h"
#include "profiler.h"
#include "shaderData.h"
#include "transform.h"
#include <numeric>

using namespace vax;
using namespace vax::gfx;

uint32_t DrawAssembler::assemble(
    vax::ecs::World& world,
    vax::gfx::IndirectDrawController& indirectDrawController,
    uint32_t frameIndex,
    uint32_t baseInstance
) noexcept {
    ZoneScopedN("DrawAssembler::assemble world");
    const auto& modelInstanceCounts = world.getDrawableModelsInstanceCounts();
    const size_t modelCount = _assetsLibrary->drawableModelCount();

    const uint32_t totalInstances =
        std::accumulate(modelInstanceCounts.begin(), modelInstanceCounts.end(), baseInstance);
    if (totalInstances > _maxInstances) {
        _logger.error("Instance buffer overflow: ", totalInstances, " > ", _maxInstances);
        return baseInstance;
    }

    _modelInstanceOffsets.resize(modelCount);
    std::exclusive_scan(
        modelInstanceCounts.begin(), modelInstanceCounts.end(), _modelInstanceOffsets.begin(), baseInstance
    );
    _modelInstanceCursors = _modelInstanceOffsets;

    world.eachCoreComponentEntity<ecs::WorldTransformComponent, ecs::DrawableModelComponent>(
        [&](ecs::Entity entity,
            ecs::WorldTransformComponent& worldTransform,
            ecs::DrawableModelComponent& drawableModel) {
            if (drawableModel.model >= modelCount) {
                return;
            }
            InstanceData instanceData{
                .model = worldTransform.modelMatrix,
                .normalMatrix = worldTransform.normalMatrix,
                .packedColor = 0,
                .flags = InstanceFlags::InstanceFlagsNone,
                .instanceId = entity.index,
                .padding = 0,
            };
            if (world.hasCoreComponent<ecs::HighlightComponent>(entity)) {
                instanceData.packedColor = world.getCoreComponentFor<ecs::HighlightComponent>(entity)->packedColor;
                instanceData.flags = InstanceFlags::IsInstanceSelected;
            }
            _ssboManager.get().updateInstance(frameIndex, _modelInstanceCursors[drawableModel.model]++, instanceData);
        }
    );

    for (uint32_t modelId = 0; modelId < modelCount; ++modelId) {
        if (modelInstanceCounts[modelId] == 0) {
            continue;
        }
        _assetsLibrary->drawableModel(modelId).prepareDrawing(
            &indirectDrawController,
            frameIndex,
            gfx::DrawableModel::DrawSettings{
            .instanceOffset = _modelInstanceOffsets[modelId],
            .instancesCount = modelInstanceCounts[modelId],
            }
        );
    }
    return totalInstances;
}

uint32_t DrawAssembler::assemble(
    const scene::SceneSnapshot& sceneSnapshot,
    vax::gfx::IndirectDrawController& indirectDrawController,
    uint32_t frameIndex,
    uint32_t baseInstance
) noexcept {
    ZoneScopedN("DrawAssembler::assemble sceneSnapshot");
    const auto& modelInstanceCounts = sceneSnapshot.getWorldSnapshot().getDrawableModelsInstanceCounts();
    const size_t modelCount = _assetsLibrary->drawableModelCount();

    const uint32_t totalInstances =
        std::accumulate(modelInstanceCounts.begin(), modelInstanceCounts.end(), baseInstance);
    if (totalInstances > _maxInstances) {
        _logger.error("Instance buffer overflow: ", totalInstances, " > ", _maxInstances);
        return baseInstance;
    }

    _modelInstanceOffsets.resize(modelCount);
    std::exclusive_scan(
        modelInstanceCounts.begin(), modelInstanceCounts.end(), _modelInstanceOffsets.begin(), baseInstance
    );
    _modelInstanceCursors = _modelInstanceOffsets;

    for (auto& entity : sceneSnapshot.getWorldSnapshot().getEntities()) {
        if (entity.drawableModel.model >= modelCount) {
            continue;
        }
        InstanceData instanceData{
            .model = entity.worldTransform.modelMatrix,
            .normalMatrix = entity.worldTransform.normalMatrix,
        };
        _ssboManager.get().updateInstance(
            frameIndex, _modelInstanceCursors[entity.drawableModel.model]++, instanceData
        );
    }

    for (uint32_t modelId = 0; modelId < modelCount; ++modelId) {
        if (modelInstanceCounts[modelId] == 0) {
            continue;
        }
        _assetsLibrary->drawableModel(modelId).prepareDrawing(
            &indirectDrawController,
            frameIndex,
            DrawableModel::DrawSettings{
            .instanceOffset = _modelInstanceOffsets[modelId],
            .instancesCount = modelInstanceCounts[modelId],
            }
        );
    }
    return totalInstances;
}