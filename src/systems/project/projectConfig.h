#pragma once

namespace vax::project {

struct ProjectConfig final {
    std::string schemeVersion;
    std::string name;
    std::string description;
    std::string author;
    std::string sceneConfigPath;
};

} // namespace vax::project