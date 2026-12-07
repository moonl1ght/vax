#pragma once

#include "bodyStorage.h"
#include "contactConstraint.h"

namespace vax::physics {

class XPBDSolver final {
  public:
    XPBDSolver(float epsilon) noexcept
        : _epsilon(epsilon) {}

    ~XPBDSolver() = default;

    void solve(BodyStorage& bodyStorage, std::vector<ContactConstraint>& contacts, float dt);

    void solveVelocities(
        BodyStorage& bodyStorage, const std::vector<ContactConstraint>& contacts, const glm::vec3& gravity, float dt
    );

  private:
    float _epsilon;
};

} // namespace vax::physics