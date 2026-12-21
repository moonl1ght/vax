#pragma once

#include "types.h"

namespace vax::math {

namespace quatops {

inline vax::quat imaginary(vax::quat q) { return vax::quat(0.0f, q.x, q.y, q.z); }

inline vax::quat imaginary(vax::vec3 v) { return vax::quat(0.0f, v.x, v.y, v.z); }

// Order of rotation is q2 * q1, i.e. apply q1 first, then q2.
inline vax::quat rotate(vax::quat q1, vax::quat q2) { return q2 * q1; }

inline vax::quat angularCorrection(vax::quat q, vax::vec3 dq) {
    return glm::normalize(q + 0.5f * rotate(q, imaginary(dq)));
}

inline vax::quat angularCorrection(vax::quat q, vax::vec3 dq, vax::real _epsilon) {
    if (glm::dot(dq, dq) < _epsilon) {
        return q;
    }
    return angularCorrection(q, dq);
}

} // namespace quatops

} // namespace vax::math