#pragma once

#include <glm/ext/vector_float3.hpp>
#include <glm/gtc/quaternion.hpp>

#include "convexUtils.h"

namespace vax::physics {

template <typename T> struct ConvexCylinder final {
    static constexpr size_t axisCount = 1;
    static constexpr size_t segmentCount = 8;

    glm::vec<3, T> center;
    glm::vec<3, T> axis;
    double radius;
    double halfHeight;

    ConvexCylinder(
        const glm::vec<3, T>& center, const glm::qua<T, glm::defaultp>& orientation, T radius, T height
    ) noexcept
        : center(center)
        , axis(glm::normalize(glm::qua<T, glm::defaultp>(orientation)) * glm::vec<3, T>(0.0, 1.0, 0.0))
        , radius(radius)
        , halfHeight(height * 0.5) {}

    T innerRadius() const noexcept { return std::min(radius, halfHeight); }

    std::array<glm::vec<3, T>, axisCount> faceNormals() const noexcept { return {axis}; }

    glm::vec<3, T> radialDirection(const glm::vec<3, T>& direction) const noexcept {
        const glm::vec<3, T> radial = direction - axis * glm::dot(direction, axis);
        const T length = glm::length(radial);
        return length > 1e-9 ? radial / length : anyPerpendicular(axis);
    }

    glm::vec<3, T> support(const glm::vec<3, T>& direction) const noexcept {
        const T side = glm::dot(direction, axis) >= 0.0 ? halfHeight : -halfHeight;
        return center + axis * side + radialDirection(direction) * radius;
    }

    std::array<Segment<T>, segmentCount> segments(const glm::vec<3, T>& toOther) const noexcept {
        const glm::vec<3, T> u = radialDirection(toOther);
        const glm::vec<3, T> v = glm::cross(axis, u);
        std::array<Segment<T>, segmentCount> result;
        for (size_t i = 0; i < segmentCount; ++i) {
            const T angle = 2.0 * glm::pi<T>() * static_cast<T>(i) / segmentCount;
            const glm::vec<3, T> rim = center + (u * std::cos(angle) + v * std::sin(angle)) * radius;
            result[i] = {rim - axis * halfHeight, rim + axis * halfHeight};
        }
        return result;
    }

    std::optional<Segment<T>> clip(const Segment<T>& segment) const noexcept {
        const glm::vec<3, T> direction = segment.second - segment.first;
        const glm::vec<3, T> start = segment.first - center;
        const T axialStart = glm::dot(start, axis);
        const T axialDirection = glm::dot(direction, axis);
        T tMin = 0.0;
        T tMax = 1.0;
        if (!clipSlab(axialStart, axialDirection, halfHeight, tMin, tMax)) {
            return std::nullopt;
        }
        const glm::vec<3, T> radialStart = start - axis * axialStart;
        const glm::vec<3, T> radialDir = direction - axis * axialDirection;
        const T a = glm::dot(radialDir, radialDir);
        const T b = glm::dot(radialStart, radialDir);
        const T c = glm::dot(radialStart, radialStart) - radius * radius;
        if (a < 1e-12) {
            if (c > 0.0) {
                return std::nullopt;
            }
        } else {
            const T discriminant = b * b - a * c;
            if (discriminant < 0.0) {
                return std::nullopt;
            }
            const T root = std::sqrt(discriminant);
            tMin = std::max(tMin, (-b - root) / a);
            tMax = std::min(tMax, (-b + root) / a);
            if (tMin > tMax) {
                return std::nullopt;
            }
        }
        return Segment<T>{segment.first + direction * tMin, segment.first + direction * tMax};
    }
};

using ConvexCylinderd = ConvexCylinder<double>;
using ConvexCylinderf = ConvexCylinder<float>;

} // namespace vax::physics