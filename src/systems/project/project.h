#pragma once

#include <string>

#include "projectConfig.h"
#include "sceneConfig.h"

namespace vax::project {

struct Project final {
    std::string name;
    std::string description;
    project::ProjectConfig projectConfig;
    scene::SceneConfig sceneConfig;
};

} // namespace vax::project