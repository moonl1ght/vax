#pragma once

#include <systems/core/ringBuffer.h>

namespace vax::sim {

class SimEnvironment final {

  public:
    SimEnvironment() noexcept = default;
    ~SimEnvironment() = default;

    SimEnvironment(const SimEnvironment&) = delete;
    SimEnvironment(SimEnvironment&&) noexcept = delete;
    SimEnvironment& operator=(const SimEnvironment&) = delete;
    SimEnvironment& operator=(SimEnvironment&&) noexcept = delete;

    void step() noexcept {};
};

} // namespace vax::sim