#pragma once

#include "bodyStorage.h"
#include "contactConstraint.h"
#include "types.h"

namespace vax::physics {

class XPBDSolver final {
  public:
    XPBDSolver(float epsilon) noexcept
        : _epsilon(epsilon) {}

    ~XPBDSolver() = default;

    void solve(BodyStorage& bodyStorage, std::vector<ContactConstraint>& contacts, vax::real dt) noexcept;

    void solveVelocities(
        BodyStorage& bodyStorage, const std::vector<ContactConstraint>& contacts, const glm::vec3& gravity, vax::real dt
    ) noexcept;

    void solveJoints(BodyStorage& bodyStorage) noexcept;

    void solveJointMotors(BodyStorage& bodyStorage, vax::real dt) noexcept;

  private:
    float _epsilon;
};

} // namespace vax::physics