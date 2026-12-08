#include "projectLoader.h"
#include "projectConfig.h"
#include "sceneConfig.h"
#include <fstream>
#include <nlohmann/json.hpp>

using namespace vax;
using namespace vax::project;

std::optional<Project> ProjectLoader::openProject(const std::string& path) noexcept {
    const std::filesystem::path projectDirectory(path);
    const std::filesystem::path projectFile = projectDirectory / projectFileName;

    auto projectJson = _readJson(projectFile);
    if (!projectJson) {
        return std::nullopt;
    }

    Project project;
    try {
        project.projectConfig = projectJson->get<ProjectConfig>();
    } catch (const std::exception& e) {
        _logger.error("Invalid project file ", projectFile.string(), ": ", e.what());
        return std::nullopt;
    }
    project.name = project.projectConfig.name;
    project.description = project.projectConfig.description;

    const std::filesystem::path sceneFile = projectDirectory / project.projectConfig.sceneConfigPath;
    auto sceneJson = _readJson(sceneFile);
    if (!sceneJson) {
        return std::nullopt;
    }
    try {
        project.sceneConfig = sceneJson->get<scene::SceneConfig>();
    } catch (const std::exception& e) {
        _logger.error("Invalid scene config ", sceneFile.string(), ": ", e.what());
        return std::nullopt;
    }

    _logger.info("Opened project '", project.name, "' from ", projectDirectory.string());
    return project;
}

std::optional<nlohmann::json> ProjectLoader::_readJson(const std::filesystem::path& file) noexcept {
    std::error_code ec;
    if (!std::filesystem::is_regular_file(file, ec)) {
        _logger.error("File not found: ", file.string());
        return std::nullopt;
    }
    std::ifstream stream(file);
    if (!stream.is_open()) {
        _logger.error("Cannot open file: ", file.string());
        return std::nullopt;
    }
    nlohmann::json json = nlohmann::json::parse(stream, nullptr, false);
    if (json.is_discarded()) {
        _logger.error("Invalid JSON: ", file.string());
        return std::nullopt;
    }
    return json;
}
