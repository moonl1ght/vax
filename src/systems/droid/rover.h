#pragma once

namespace vax::droid {

class Rover final {
  public:
    explicit Rover() noexcept;
    ~Rover() = default;

    Rover(const Rover& other) = delete;
    Rover(Rover&& other) noexcept = delete;
    Rover& operator=(const Rover& other) = delete;
    Rover& operator=(Rover&& other) noexcept = delete;
};

} // namespace vax::droid