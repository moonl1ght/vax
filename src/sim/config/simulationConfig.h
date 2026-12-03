#pragma once

#include "physicsConfig.h"

namespace vax::sim {

struct SimulationConfig final {
    enum class Mode {
        UNCAPPED, // no fps limit
        LOCKED,   // fixed fps
    };

    static SimulationConfig defaultConfig() noexcept { return SimulationConfig{}; }

    bool enableThreadAffinity = false;

    std::optional<physics::PhysicsConfig> physicsConfig;

    Mode loopMode = Mode::UNCAPPED;

    float fixedFps = 60.0f;
};

} // namespace vax::sim