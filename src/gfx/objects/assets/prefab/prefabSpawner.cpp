#include "prefabSpawner.h"

using namespace vax::ecs;
using namespace vax::gfx;
using namespace vax;

Entity
PrefabSpawner::spawnPrefab(vax::ecs::World& world, const Prefab& prefab, const PrefabSpawnInfo& spawnInfo) noexcept {
    const size_t count = prefab.nodes.size();
    if (count == 0) {
        return NullEntity;
    }

    std::vector<Entity> entities(count);
    for (size_t i = 0; i < count; ++i) {
        entities[i] = world.createEntity();
    }

    std::vector<HierarchyComponent> hierarchies(count);
    std::vector<int32_t> firstChildIndex(count, -1);

    for (size_t i = 0; i < count; ++i) {
        int32_t parent = prefab.nodes[i].parentIndex;
        if (parent < 0) {
            continue;
        }
        hierarchies[i].parent = entities[parent];
        hierarchies[i].depth = hierarchies[parent].depth + 1;
        if (int32_t next = firstChildIndex[parent]; next >= 0) {
            hierarchies[i].nextSibling = entities[next];
            hierarchies[next].prevSibling = entities[i];
        }
        firstChildIndex[parent] = static_cast<int32_t>(i);
        hierarchies[parent].firstChild = entities[i];
    }

    std::vector<glm::mat4> worldMatrices(count);
    for (size_t i = 0; i < count; ++i) {
        const auto& node = prefab.nodes[i];
        Entity entity = entities[i];
        const auto& localTransform = node.parentIndex < 0 ? spawnInfo.rootTransform : node.localTransform;
        worldMatrices[i] = node.parentIndex < 0 ? localTransform.getModelMatrix()
                                                : worldMatrices[node.parentIndex] * localTransform.getModelMatrix();
        math::TransformMatrixHandle matrixHandle(worldMatrices[i]);

        world.addComponentFor<NameComponent>(entity, node.name);
        world.addComponentFor<TransformComponent>(entity, localTransform);
        world.addComponentFor<WorldTransformComponent>(
            entity,
            WorldTransformComponent{
            .modelMatrix = matrixHandle.getModelMatrix(),
            .normalMatrix = matrixHandle.getNormalMatrix(),
            }
        );
        world.addComponentFor<HierarchyComponent>(entity, hierarchies[i]);
        world.addComponentFor<InstanceComponent>(entity, spawnInfo.instanceIndex);
        if (node.model.has_value()) {
            world.addComponentFor<DrawableModelComponent>(entity, *node.model);
        }
    }
    return entities[0];
}