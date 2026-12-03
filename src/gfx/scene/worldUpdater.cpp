#include "worldUpdater.h"
#include "components.h"
#include "profiler.h"
#include "world.h"

using namespace vax;
using namespace vax::gfx;

void WorldUpdater::updateTransforms(ecs::World& world) noexcept {
    ZoneScopedN("DrawAssembler::updateTransforms");
    _dirtyEntities.clear();
    world.eachCoreComponentEntity<ecs::TransformDirtyComponent>([&](ecs::Entity entity, ecs::TransformDirtyComponent&) {
        _dirtyEntities.push_back(entity);
    });
    if (_dirtyEntities.empty()) {
        return;
    }

    for (ecs::Entity entity : _dirtyEntities) {
        if (_hasDirtyParent(world, entity)) {
            continue;
        }
        _updateSubtreeTransforms(world, entity);
    }

    for (ecs::Entity entity : _dirtyEntities) {
        world.removeComponentFor<ecs::TransformDirtyComponent>(entity);
    }
}

bool WorldUpdater::_hasDirtyParent(const vax::ecs::World& world, vax::ecs::Entity entity) const noexcept {
    const ecs::HierarchyComponent* hierarchy = world.getCoreComponentFor<ecs::HierarchyComponent>(entity);
    while (hierarchy && !hierarchy->parent.isNull()) {
        if (world.hasCoreComponent<ecs::TransformDirtyComponent>(hierarchy->parent)) {
            return true;
        }
        hierarchy = world.getCoreComponentFor<ecs::HierarchyComponent>(hierarchy->parent);
    }
    return false;
}

void WorldUpdater::_updateSubtreeTransforms(ecs::World& world, ecs::Entity root) noexcept {
    _subtreeStack.clear();
    _subtreeStack.push_back(root);
    while (!_subtreeStack.empty()) {
        ecs::Entity entity = _subtreeStack.back();
        _subtreeStack.pop_back();

        auto* transform = world.getCoreComponentFor<ecs::TransformComponent>(entity);
        auto* worldTransform = world.getCoreComponentFor<ecs::WorldTransformComponent>(entity);
        if (!transform || !worldTransform) [[unlikely]] {
            continue;
        }
        const ecs::HierarchyComponent* hierarchy = world.getCoreComponentFor<ecs::HierarchyComponent>(entity);

        glm::mat4 parentMatrix(1.0f);
        if (hierarchy && !hierarchy->parent.isNull()) {
            if (const auto* parentWorld = world.getCoreComponentFor<ecs::WorldTransformComponent>(hierarchy->parent)) {
                parentMatrix = parentWorld->modelMatrix;
            }
        }
        math::TransformMatrixHandle matrixHandle(parentMatrix * transform->transform.getModelMatrix());
        worldTransform->modelMatrix = matrixHandle.getModelMatrix();
        worldTransform->normalMatrix = matrixHandle.getNormalMatrix();

        if (!hierarchy) {
            continue;
        }
        for (ecs::Entity child = hierarchy->firstChild; !child.isNull();) {
            _subtreeStack.push_back(child);
            const ecs::HierarchyComponent* childHierarchy = world.getCoreComponentFor<ecs::HierarchyComponent>(child);
            child = childHierarchy ? childHierarchy->nextSibling : ecs::NullEntity;
        }
    }
}