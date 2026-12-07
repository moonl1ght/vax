#include "aabb.h"

using namespace vax;
using namespace vax::physics;

AABB AABB::sphere(const glm::vec3& center, float radius) noexcept {
    return AABB(center - glm::vec3(radius), center + glm::vec3(radius));
}

AABB AABB::plane(const glm::vec3& normal, float distance) noexcept {
    return AABB(glm::vec3(-std::numeric_limits<float>::infinity()), glm::vec3(std::numeric_limits<float>::infinity()));
}

AABB AABB::capsule(const glm::vec3& center, const glm::quat& orientation, float radius, float height) noexcept {
    const float halfSegment = glm::max(height * 0.5f - radius, 0.0f);
    const glm::vec3 axis = orientation * glm::vec3(0.0f, 1.0f, 0.0f);
    const glm::vec3 extent = glm::abs(axis) * halfSegment + glm::vec3(radius);
    return AABB(center - extent, center + extent);
}

AABB AABB::box(const glm::vec3& center, const glm::quat& orientation, const glm::vec3& size) noexcept {
    const glm::vec3 halfExtents = size * 0.5f;
    const glm::mat3 rotation = glm::mat3_cast(orientation);
    const glm::vec3 extent = glm::abs(rotation[0]) * halfExtents.x + glm::abs(rotation[1]) * halfExtents.y +
                             glm::abs(rotation[2]) * halfExtents.z;
    return AABB(center - extent, center + extent);
}

AABB AABB::cylinder(const glm::vec3& center, const glm::quat& orientation, float radius, float height) noexcept {
    const glm::vec3 axis = orientation * glm::vec3(0.0f, 1.0f, 0.0f);
    const glm::vec3 discExtent = glm::sqrt(glm::max(glm::vec3(1.0f) - axis * axis, glm::vec3(0.0f))) * radius;
    const glm::vec3 extent = glm::abs(axis) * (height * 0.5f) + discExtent;
    return AABB(center - extent, center + extent);
}