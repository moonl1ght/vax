#include "worldUpdater.h"
#include "components.h"
#include "matrix.h"
#include "profiler.h"
#include "world.h"

using namespace vax;
using namespace vax::ecs;

void WorldUpdater::updateTransforms(ecs::World& world) noexcept {
    ZoneScopedN("DrawAssembler::updateTransforms");
    world.eachComponentEntity<ecs::TransformDirtyComponent>([&](ecs::Entity entity, ecs::TransformDirtyComponent&) {
        _dirtyEntities.push_back(entity);
    });
    if (_dirtyEntities.empty()) {
        return;
    }

    const size_t dirtyCount = _dirtyEntities.size();
    for (size_t i = 0; i < dirtyCount; ++i) {
        const ecs::Entity entity = _dirtyEntities[i];
        if (_hasDirtyParent(world, entity)) {
            continue;
        }
        _updateSubtreeTransforms(world, entity);
    }
}

void WorldUpdater::finilize(ecs::World& world) noexcept {
    for (ecs::Entity entity : _dirtyEntities) {
        world.removeComponentFor<ecs::TransformDirtyComponent>(entity);
    }
    _dirtyEntities.clear();
    _subtreeStack.clear();
}

bool WorldUpdater::_hasDirtyParent(const vax::ecs::World& world, vax::ecs::Entity entity) const noexcept {
    const ecs::HierarchyComponent* hierarchy = world.getComponentFor<ecs::HierarchyComponent>(entity);
    while (hierarchy && !hierarchy->parent.isNull()) {
        if (world.hasComponent<ecs::TransformDirtyComponent>(hierarchy->parent)) {
            return true;
        }
        hierarchy = world.getComponentFor<ecs::HierarchyComponent>(hierarchy->parent);
    }
    return false;
}

void WorldUpdater::_updateSubtreeTransforms(ecs::World& world, ecs::Entity root) noexcept {
    _subtreeStack.push_back(root);
    while (!_subtreeStack.empty()) {
        ecs::Entity entity = _subtreeStack.back();
        _subtreeStack.pop_back();

        auto* transform = world.getComponentFor<ecs::TransformComponent>(entity);
        auto* worldTransform = world.getComponentFor<ecs::WorldTransformComponent>(entity);
        if (!transform || !worldTransform) [[unlikely]] {
            continue;
        }
        const ecs::HierarchyComponent* hierarchy = world.getComponentFor<ecs::HierarchyComponent>(entity);

        glm::mat4 parentMatrix(1.0f);
        if (hierarchy && !hierarchy->parent.isNull()) {
            if (const auto* parentWorld = world.getComponentFor<ecs::WorldTransformComponent>(hierarchy->parent)) {
                parentMatrix = parentWorld->modelMatrix;
            }
        }
        auto modelMatrix = parentMatrix * transform->transform.getModelMatrix();
        worldTransform->modelMatrix = modelMatrix;
        worldTransform->normalMatrix = math::matops::normalFromModel(modelMatrix);

        if (world.addComponentFor<ecs::TransformDirtyComponent>(entity)) {
            _dirtyEntities.push_back(entity);
        }

        if (!hierarchy) {
            continue;
        }
        for (ecs::Entity child = hierarchy->firstChild; !child.isNull();) {
            _subtreeStack.push_back(child);
            const ecs::HierarchyComponent* childHierarchy = world.getComponentFor<ecs::HierarchyComponent>(child);
            child = childHierarchy ? childHierarchy->nextSibling : ecs::NullEntity;
        }
    }
}