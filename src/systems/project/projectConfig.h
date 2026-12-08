#pragma once

#include <nlohmann/json.hpp>
#include <string>

namespace vax::project {

struct ProjectConfig final {
    std::string schemeVersion;
    std::string name;
    std::string description;
    std::string author;
    std::string sceneConfigPath;
};

inline void from_json(const nlohmann::json& json, ProjectConfig& config) {
    json.at("schemeVersion").get_to(config.schemeVersion);
    json.at("name").get_to(config.name);
    json.at("sceneConfigPath").get_to(config.sceneConfigPath);
    config.description = json.value("description", std::string{});
    config.author = json.value("author", std::string{});
}

inline void to_json(nlohmann::json& json, const ProjectConfig& config) {
    json = {
        {"schemeVersion", config.schemeVersion},
        {"name", config.name},
        {"description", config.description},
        {"author", config.author},
        {"sceneConfigPath", config.sceneConfigPath},
    };
}

} // namespace vax::project
