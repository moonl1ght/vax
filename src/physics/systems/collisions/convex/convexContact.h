#pragma once

#include <algorithm>
#include <array>
#include <cstdint>
#include <glm/glm.hpp>
#include <glm/gtc/constants.hpp>
#include <glm/gtc/quaternion.hpp>
#include <limits>
#include <optional>
#include <utility>
#include <vector>

namespace vax::physics {

template <typename T> struct ConvexContact final {
    struct Contact final {
        glm::vec<3, T> normal;
        T depth;
        glm::vec<3, T> pointOnFirst;
        glm::vec<3, T> pointOnSecond;
    };

    template <typename First, typename Second>
    static std::optional<Contact> findContact(const First& first, const Second& second) noexcept {
        const auto penetration = _findPenetration(first, second);
        if (!penetration) {
            return std::nullopt;
        }
        const glm::vec<3, T>& normal = penetration->normal;
        const T firstLevel = glm::dot(first.support(normal), normal);
        const T secondLevel = glm::dot(second.support(-normal), normal);

        glm::vec<3, T> weightedSum(0.0);
        T weightSum = 0.0;
        auto addPoint = [&](const glm::vec<3, T>& point, T depth) {
            const T weight = std::max(depth, 0.0);
            weightedSum += point * weight;
            weightSum += weight;
        };
        for (const auto& segment : first.segments(normal)) {
            if (const auto clipped = second.clip(segment)) {
                addPoint(clipped->first, glm::dot(clipped->first, normal) - secondLevel);
                addPoint(clipped->second, glm::dot(clipped->second, normal) - secondLevel);
            }
        }
        for (const auto& segment : second.segments(-normal)) {
            if (const auto clipped = first.clip(segment)) {
                addPoint(clipped->first, firstLevel - glm::dot(clipped->first, normal));
                addPoint(clipped->second, firstLevel - glm::dot(clipped->second, normal));
            }
        }

        const glm::vec<3, T> point =
            weightSum > 1e-12 ? weightedSum / weightSum : (first.support(normal) + second.support(-normal)) * 0.5;
        const glm::vec<3, T> pointOnFirst = point + normal * (firstLevel - glm::dot(point, normal));
        return Contact{
            .normal = glm::vec<3, T>(normal),
            .depth = static_cast<T>(penetration->depth),
            .pointOnFirst = glm::vec<3, T>(pointOnFirst),
            .pointOnSecond = glm::vec<3, T>(pointOnFirst - normal * penetration->depth),
        };
    }

  private:
    struct Penetration final {
        glm::vec<3, T> normal;
        T depth;
    };

    template <typename First, typename Second>
    static std::optional<Penetration> _findPenetration(const First& first, const Second& second) noexcept {
        constexpr int maxIterations = 64;
        constexpr T tolerance = 1e-7;
        constexpr T faceBias = 0.99;

        auto support = [&](const glm::vec<3, T>& n) { return first.support(n) - second.support(-n); };

        Penetration best{.normal = glm::vec<3, T>(0.0), .depth = std::numeric_limits<T>::max()};
        auto testFaceNormal = [&](const glm::vec<3, T>& axis) {
            for (const glm::vec<3, T>& n : {axis, -axis}) {
                const T overlap = glm::dot(support(n), n);
                if (overlap < best.depth) {
                    best = {.normal = n, .depth = overlap};
                }
            }
        };
        for (const auto& axis : first.faceNormals()) {
            testFaceNormal(axis);
        }
        for (const auto& axis : second.faceNormals()) {
            testFaceNormal(axis);
        }
        if (best.depth <= 0.0) {
            return std::nullopt;
        }
        const Penetration bestFace = best;

        struct Face final {
            std::array<uint32_t, 3> vertices;
            glm::vec<3, T> normal;
            T distance;
        };

        const glm::vec<3, T> center = first.center - second.center;
        const T radius = (first.innerRadius() + second.innerRadius()) * 0.5;
        std::vector<glm::vec<3, T>> vertices = {
            center + glm::vec<3, T>(radius, 0.0, 0.0),
            center - glm::vec<3, T>(radius, 0.0, 0.0),
            center + glm::vec<3, T>(0.0, radius, 0.0),
            center - glm::vec<3, T>(0.0, radius, 0.0),
            center + glm::vec<3, T>(0.0, 0.0, radius),
            center - glm::vec<3, T>(0.0, 0.0, radius),
        };
        std::vector<Face> faces;
        faces.reserve(128);
        auto addFace = [&](uint32_t a, uint32_t b, uint32_t c) {
            const glm::vec<3, T> normal = glm::cross(vertices[b] - vertices[a], vertices[c] - vertices[a]);
            const T length = glm::length(normal);
            if (length < 1e-14) {
                return false;
            }
            const glm::vec<3, T> unit = normal / length;
            faces.push_back({.vertices = {a, b, c}, .normal = unit, .distance = glm::dot(unit, vertices[a])});
            return true;
        };
        for (uint32_t i = 0; i < 8; ++i) {
            const uint32_t x = (i & 1u) ? 1 : 0;
            const uint32_t y = (i & 2u) ? 3 : 2;
            const uint32_t z = (i & 4u) ? 5 : 4;
            const bool isMirrored = ((i & 1u) ^ ((i >> 1) & 1u) ^ ((i >> 2) & 1u)) != 0;
            isMirrored ? addFace(x, z, y) : addFace(x, y, z);
        }

        std::vector<std::pair<uint32_t, uint32_t>> horizon;
        for (int iteration = 0; iteration < maxIterations; ++iteration) {
            const Face nearest = *std::min_element(faces.begin(), faces.end(), [](const Face& a, const Face& b) {
                return a.distance < b.distance;
            });
            if (nearest.distance >= best.depth - tolerance) {
                break;
            }
            const glm::vec<3, T> vertex = support(nearest.normal);
            const T overlap = glm::dot(vertex, nearest.normal);
            if (overlap <= 0.0) {
                return std::nullopt;
            }
            if (overlap < best.depth) {
                best = {.normal = nearest.normal, .depth = overlap};
            }
            if (overlap - nearest.distance < tolerance) {
                break;
            }

            horizon.clear();
            std::erase_if(faces, [&](const Face& face) {
                if (glm::dot(face.normal, vertex) - face.distance <= 1e-12) {
                    return false;
                }
                for (int i = 0; i < 3; ++i) {
                    const uint32_t from = face.vertices[i];
                    const uint32_t to = face.vertices[(i + 1) % 3];
                    const auto shared = std::find(horizon.begin(), horizon.end(), std::pair(to, from));
                    if (shared != horizon.end()) {
                        horizon.erase(shared);
                    } else {
                        horizon.emplace_back(from, to);
                    }
                }
                return true;
            });
            const uint32_t vertexIndex = static_cast<uint32_t>(vertices.size());
            vertices.push_back(vertex);
            bool isValid = !horizon.empty();
            for (const auto& [from, to] : horizon) {
                isValid = isValid && addFace(from, to, vertexIndex);
            }
            if (!isValid) {
                break;
            }
        }

        return best.depth < bestFace.depth * faceBias ? best : bestFace;
    }
};

using ConvexContactF = ConvexContact<float>;
using ConvexContactD = ConvexContact<double>;

} // namespace vax::physics
