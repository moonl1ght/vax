#include "physicsWorldUpdater.h"

using namespace vax::physics;

void PhysicsWorldUpdater::update(vax::ecs::World& world, const BodyStorage& bodyStorage) noexcept {
    for (size_t i = 0; i < bodyStorage.getDynamicBodies().size(); ++i) {
        auto& body = bodyStorage.getDynamicBodies()[i];
        auto transformComponent = world.getComponentFor<ecs::TransformComponent>(body.entity);
        if (transformComponent) [[likely]] {
            transformComponent->transform.setPosition(body.position);
            transformComponent->transform.setOrientation(body.orientation);
            world.addComponentFor<ecs::TransformDirtyComponent>(body.entity);
        }
    }
}