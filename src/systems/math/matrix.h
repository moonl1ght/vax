#pragma once

#include "types.h"

namespace vax::math {

struct MatrixOperation final {
    inline static vax::mat3 normalFromModel(const vax::mat4& model) {
        glm::mat3 upperLeft = glm::mat3(model);
        return glm::mat4(glm::transpose(glm::inverse(upperLeft)));
    }

    inline static void printMatrix(const vax::mat4& matrix) {
        std::cout << "Matrix: " << matrix[0].x << ", " << matrix[0].y << ", " << matrix[0].z << ", " << matrix[0].w
                  << std::endl;
        std::cout << "Matrix: " << matrix[1].x << ", " << matrix[1].y << ", " << matrix[1].z << ", " << matrix[1].w
                  << std::endl;
        std::cout << "Matrix: " << matrix[2].x << ", " << matrix[2].y << ", " << matrix[2].z << ", " << matrix[2].w
                  << std::endl;
        std::cout << "Matrix: " << matrix[3].x << ", " << matrix[3].y << ", " << matrix[3].z << ", " << matrix[3].w
                  << std::endl;
    }
};

} // namespace vax::math