#pragma once

namespace vax::droid {

class Droid final {
  public:
    explicit Droid() noexcept;
    ~Droid() = default;

    Droid(const Droid& other) = delete;
    Droid(Droid&& other) noexcept = delete;
    Droid& operator=(const Droid& other) = delete;
    Droid& operator=(Droid&& other) noexcept = delete;

  private:
};

} // namespace vax::droid