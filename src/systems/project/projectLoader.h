#pragma once

namespace vax::project {

class ProjectLoader final {
  public:
    explicit ProjectLoader() noexcept {};

    ~ProjectLoader();

    ProjectLoader(const ProjectLoader&) = delete;
    ProjectLoader& operator=(const ProjectLoader&) = delete;
    ProjectLoader(ProjectLoader&&) noexcept = delete;
    ProjectLoader& operator=(ProjectLoader&&) noexcept = delete;
};

} // namespace vax::project