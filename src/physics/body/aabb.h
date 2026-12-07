#pragma once

namespace vax::physics {

struct AABB final {
    glm::vec3 min = glm::vec3(0.0f);
    glm::vec3 max = glm::vec3(0.0f);

    explicit AABB(const glm::vec3& min, const glm::vec3& max) noexcept
        : min(min)
        , max(max) {};

    static AABB sphere(const glm::vec3& center, float radius) noexcept;

    static AABB plane(const glm::vec3& normal, float distance) noexcept;

    static AABB capsule(const glm::vec3& center, const glm::quat& orientation, float radius, float height) noexcept;

    static AABB box(const glm::vec3& center, const glm::quat& orientation, const glm::vec3& size) noexcept;

    static AABB cylinder(const glm::vec3& center, const glm::quat& orientation, float radius, float height) noexcept;

    inline bool intersects(const AABB& other) const noexcept {
        return this->min.x <= other.max.x && other.min.x <= this->max.x && this->min.y <= other.max.y &&
               other.min.y <= this->max.y && this->min.z <= other.max.z && other.min.z <= this->max.z;
    }
};

} // namespace vax::physics