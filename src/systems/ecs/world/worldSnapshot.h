#pragma once

#include "world.h"

namespace vax::ecs {

class WorldSnapshot final {
  public:
    WorldSnapshot(ecs::World& world);
    ~WorldSnapshot();
};
} // namespace vax::ecs