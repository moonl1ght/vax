#pragma once

#include <glm/ext/vector_float3.hpp>
#include <glm/gtc/quaternion.hpp>
#include <utility>

namespace vax::physics {

template <typename T> using Segment = std::pair<glm::vec<3, T>, glm::vec<3, T>>;

template <typename T> glm::vec<3, T> anyPerpendicular(const glm::vec<3, T>& v) noexcept {
    const glm::vec<3, T> other = std::abs(v.x) < 0.5 ? glm::vec<3, T>(1.0, 0.0, 0.0) : glm::vec<3, T>(0.0, 1.0, 0.0);
    return glm::normalize(glm::cross(v, other));
}

template <typename T>
bool clipSlab(T start, T direction, T half, T& tMin, T& tMax, T epsilon = static_cast<T>(1e-12)) noexcept {
    if (std::abs(direction) < epsilon) {
        return std::abs(start) <= half;
    }
    const T t1 = (-half - start) / direction;
    const T t2 = (half - start) / direction;
    tMin = std::max(tMin, std::min(t1, t2));
    tMax = std::min(tMax, std::max(t1, t2));
    return tMin <= tMax;
}

} // namespace vax::physics