#include "worldSnapshot.h"

using namespace vax::ecs;

void WorldSnapshot::capture(const World& world) noexcept {
    _entities.clear();
    world.eachCoreComponentEntity<WorldTransformComponent, DrawableModelComponent>(
        [&](Entity entity, const WorldTransformComponent& worldTransform, const DrawableModelComponent& drawableModel) {
            _entities.push_back({
                .entity = entity,
                .worldTransform = worldTransform,
                .drawableModel = drawableModel,
            });
        }
    );
    _drawableModelsInstanceCounts.resize(world.getDrawableModelsInstanceCounts().size());
    std::copy(
        world.getDrawableModelsInstanceCounts().begin(),
        world.getDrawableModelsInstanceCounts().end(),
        _drawableModelsInstanceCounts.begin()
    );
}
