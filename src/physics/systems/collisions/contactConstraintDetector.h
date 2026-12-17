#pragma once

#include <optional>

#include "contactConstraint.h"

namespace vax::physics {

class ContactConstraintDetector final {
  public:
    enum class StaticBodyIndex : uint32_t {
        First = 0,
        Second = 1,
        None = 2,
    };

    explicit ContactConstraintDetector(float epsilon) noexcept
        : _epsilon(epsilon) {}

    ~ContactConstraintDetector() = default;

    std::optional<ContactConstraint> sphereToSphere(
        std::pair<ContactConstraint::SphereBody, ContactConstraint::SphereBody> bodies,
        std::optional<StaticBodyIndex> staticBodyIndex
    ) noexcept;

    std::optional<ContactConstraint>
    sphereToPlane(std::pair<ContactConstraint::SphereBody, ContactConstraint::PlaneBody> bodies) noexcept;

    std::optional<ContactConstraint> sphereToBox(
        std::pair<ContactConstraint::SphereBody, ContactConstraint::BoxBody> bodies,
        std::optional<StaticBodyIndex> staticBodyIndex
    ) noexcept;

    ContactConstraintArray
    boxToPlane(std::pair<ContactConstraint::BoxBody, ContactConstraint::PlaneBody> bodies) noexcept;

    std::optional<ContactConstraint> boxToBox(
        std::pair<ContactConstraint::BoxBody, ContactConstraint::BoxBody> bodies,
        std::optional<StaticBodyIndex> staticBodyIndex
    ) noexcept;

    std::optional<ContactConstraint> cylinderToCylinder(
        std::pair<ContactConstraint::CylinderBody, ContactConstraint::CylinderBody> bodies,
        std::optional<StaticBodyIndex> staticBodyIndex
    ) noexcept;

    std::optional<ContactConstraint> cylinderToBox(
        std::pair<ContactConstraint::CylinderBody, ContactConstraint::BoxBody> bodies,
        std::optional<StaticBodyIndex> staticBodyIndex
    ) noexcept;

    std::optional<ContactConstraint>
    cylinderToPlane(std::pair<ContactConstraint::CylinderBody, ContactConstraint::PlaneBody> bodies) noexcept;

    std::optional<ContactConstraint> cylinderToSphere(
        std::pair<ContactConstraint::CylinderBody, ContactConstraint::SphereBody> bodies,
        std::optional<StaticBodyIndex> staticBodyIndex
    ) noexcept;

  private:
    float _epsilon;
};

} // namespace vax::physics