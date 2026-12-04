#pragma once

#include "physicsConfig.h"

namespace vax::sim {

struct SimulationConfig final {
    enum class Mode {
        UNLOCKED, // no RTF limit
        LOCKED,   // RTF = 1
    };

    static SimulationConfig defaultConfig() noexcept { return SimulationConfig{}; }

    bool enableThreadAffinity = false;

    std::optional<physics::PhysicsConfig> physicsConfig = physics::PhysicsConfig::defaultConfig();

    Mode loopMode = Mode::LOCKED;
};

} // namespace vax::sim