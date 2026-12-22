#pragma once

namespace vax::droid {

class DroidSystem final {

  public:
    DroidSystem() noexcept = default;
    ~DroidSystem() = default;

    DroidSystem(const DroidSystem&) = delete;
    DroidSystem(DroidSystem&&) noexcept = delete;
    DroidSystem& operator=(const DroidSystem&) = delete;
    DroidSystem& operator=(DroidSystem&&) noexcept = delete;

    void step() noexcept {};

  private:
};

} // namespace vax::droid