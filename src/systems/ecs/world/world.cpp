#include "world.h"

using namespace vax::ecs;

Entity World::createEntity() {
    if (!_freeIndices.empty()) {
        uint32_t index = _freeIndices.back();
        _freeIndices.pop_back();
        return Entity{.index = index, .generation = _generations[index]};
    }
    uint32_t index = static_cast<uint32_t>(_generations.size());
    _generations.push_back(0);
    return Entity{.index = index, .generation = 0};
}

bool World::isEntityAlive(Entity entity) const {
    return !entity.isNull() && entity.index < _generations.size() && _generations[entity.index] == entity.generation;
}
