#include "worldSnapshotWriter.h"
#include "components.h"

using namespace vax;
using namespace vax::ecs;

void WorldSnapshotWriter::write(WorldSnapshot& snapshot, uint32_t slotIndex, const ecs::World& world) noexcept {
    const uint8_t slotMask = 1u << slotIndex;
    if (_entityPendingUpdateMasks.size() != snapshot.getEntities().size()) [[unlikely]] {
        _entityPendingUpdateMasks.resize(snapshot.getEntities().size(), AllSlotsMask);
    }
    for (size_t i = 0; i < snapshot.getEntities().size(); ++i) {
        const auto& snapshotEntity = snapshot.getEntities()[i];
        auto isDirty = world.hasComponent<ecs::TransformDirtyComponent>(snapshotEntity.entity);
        auto worldTransform = world.getComponentFor<ecs::WorldTransformComponent>(snapshotEntity.entity);
        
        if (!worldTransform) [[unlikely]] {
            _logger.error("WorldTransformComponent not found for entity:", snapshotEntity.entity.index);
            continue;
        }
        if (isDirty) {
            _entityPendingUpdateMasks[i] = AllSlotsMask;
        }
        if (slotMask & _entityPendingUpdateMasks[i]) {
            snapshot.getEntities()[i].worldTransform = *worldTransform;
            _entityPendingUpdateMasks[i] &= ~slotMask;
        }
    }
    const auto& modelInstanceCounts = world.getDrawableModelsInstanceCounts();
    snapshot.getDrawableModelsInstanceCounts().resize(modelInstanceCounts.size());
    std::copy(
        modelInstanceCounts.begin(), modelInstanceCounts.end(), snapshot.getDrawableModelsInstanceCounts().begin()
    );
}