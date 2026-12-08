#pragma once

#include <filesystem>
#include <optional>
#include <string>

#include "logger.h"
#include "project.h"

namespace vax::project {

class ProjectLoader final {
  public:
    explicit ProjectLoader() noexcept {};

    ~ProjectLoader() = default;

    ProjectLoader(const ProjectLoader&) = delete;
    ProjectLoader& operator=(const ProjectLoader&) = delete;
    ProjectLoader(ProjectLoader&&) noexcept = delete;
    ProjectLoader& operator=(ProjectLoader&&) noexcept = delete;

    std::optional<Project> openProject(const std::string& path) noexcept;

  private:
    dev::Logger _logger = dev::Logger("ProjectLoader");

    const char* projectFileName = ".vax";

    std::optional<nlohmann::json> _readJson(const std::filesystem::path& file) noexcept;
};

} // namespace vax::project