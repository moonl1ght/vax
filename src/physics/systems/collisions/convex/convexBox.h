#pragma once

#include <glm/ext/vector_float3.hpp>
#include <glm/gtc/quaternion.hpp>

#include "convexUtils.h"

namespace vax::physics {

template <typename T> struct ConvexBox final {
    static constexpr size_t axisCount = 3;
    static constexpr size_t segmentCount = 12;

    glm::vec<3, T> center;
    glm::mat<3, 3, T> axes;
    glm::vec<3, T> half;

    ConvexBox(
        const glm::vec<3, T>& center, const glm::qua<T, glm::defaultp>& orientation, const glm::vec<3, T>& size
    ) noexcept
        : center(center)
        , axes(glm::mat3_cast(glm::normalize(glm::qua<T, glm::defaultp>(orientation))))
        , half(glm::vec<3, T>(size) * 0.5) {}

    T innerRadius() const noexcept { return std::min({half.x, half.y, half.z}); }

    std::array<glm::vec<3, T>, axisCount> faceNormals() const noexcept { return {axes[0], axes[1], axes[2]}; }

    glm::vec<3, T> support(const glm::vec<3, T>& direction) const noexcept {
        glm::vec<3, T> point = center;
        for (int i = 0; i < 3; ++i) {
            point += axes[i] * (glm::dot(direction, axes[i]) >= 0.0 ? half[i] : -half[i]);
        }
        return point;
    }

    std::array<Segment<T>, segmentCount> segments(const glm::vec<3, T>&) const noexcept {
        std::array<Segment<T>, segmentCount> result;
        size_t count = 0;
        for (int i = 0; i < 3; ++i) {
            const glm::vec<3, T> along = axes[i] * half[i];
            const glm::vec<3, T> u = axes[(i + 1) % 3] * half[(i + 1) % 3];
            const glm::vec<3, T> v = axes[(i + 2) % 3] * half[(i + 2) % 3];
            for (const glm::vec<3, T>& offset : {u + v, u - v, -u + v, -u - v}) {
                result[count++] = {center + offset - along, center + offset + along};
            }
        }
        return result;
    }

    std::optional<Segment<T>> clip(const Segment<T>& segment) const noexcept {
        const glm::vec<3, T> direction = segment.second - segment.first;
        const glm::vec<3, T> localStart = (segment.first - center) * axes;
        const glm::vec<3, T> localDirection = direction * axes;
        T tMin = 0.0;
        T tMax = 1.0;
        for (int i = 0; i < 3; ++i) {
            if (!clipSlab(localStart[i], localDirection[i], half[i], tMin, tMax)) {
                return std::nullopt;
            }
        }
        return Segment<T>{segment.first + direction * tMin, segment.first + direction * tMax};
    }
};

using ConvexBoxd = ConvexBox<double>;
using ConvexBoxf = ConvexBox<float>;

} // namespace vax::physics