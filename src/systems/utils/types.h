#pragma once

#include <glm/glm.hpp>

namespace vax {

using real = float;
using real_64 = double;
using vec2 = glm::vec<2, real>;
using vec2_64 = glm::vec<2, real_64>;
using vec3 = glm::vec<3, real>;
using vec3_64 = glm::vec<3, real_64>;
using vec4 = glm::vec<4, real>;
using vec4_64 = glm::vec<4, real_64>;
using mat2 = glm::mat<2, 2, real>;
using mat2_64 = glm::mat<2, 2, real_64>;
using mat3 = glm::mat<3, 3, real>;
using mat3_64 = glm::mat<3, 3, real_64>;
using mat4 = glm::mat<4, 4, real>;
using mat4_64 = glm::mat<4, 4, real_64>;
using quat = glm::qua<real>;
using quat_64 = glm::qua<real_64>;

} // namespace vax