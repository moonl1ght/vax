#pragma once

#include "types.h"

namespace vax::math {

namespace vecops {

inline vax::vec3 toLocalDirection(const vax::quat& q, const vax::vec3& vector) { return glm::conjugate(q) * vector; }

inline vax::vec3 toWorldDirection(const vax::quat& q, const vax::vec3& vector) { return q * vector; }

inline vax::vec3 toLocalPosition(const vax::vec3& pos, const vax::quat& q, const vax::vec3& worldPoint) noexcept {
    return glm::conjugate(q) * (worldPoint - pos);
}

inline vax::vec3 toWorldPosition(const vax::vec3& pos, const vax::quat& q, const vax::vec3& localPoint) noexcept {
    return pos + (q * localPoint);
}

} // namespace vecops

} // namespace vax::math