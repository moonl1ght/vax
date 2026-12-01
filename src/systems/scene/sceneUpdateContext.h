#pragma once

#include "shaderResourceHandle.h"
#include <cstdint>
#include <glm/glm.hpp>

namespace vax::scene {

struct EditorCameraUpdateContext {
    enum class Action : uint32_t {
        ROTATE = 0,
        ZOOM = 1,
        ALL_ACTIONS = 2,
    };

    Action action = Action::ALL_ACTIONS;
    glm::vec2 rotateBy = glm::vec2(0.0f, 0.0f);
    float zoomBy = 0.0f;
};

struct SceneUpdateContext final {
    uint32_t currentFrame;
    ShaderResourceIndex shadowMapIndex = NullShaderResourceIndex;
};

} // namespace vax::scene