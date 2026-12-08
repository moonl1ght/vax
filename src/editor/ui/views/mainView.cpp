#include "mainView.h"
#undef Status
#include "imgui.h"
#include "paths.h"
#include "physicsDemoMenu.h"
#include "viewManager.h"
#include <filesystem>
#include <utility>

using namespace vax::editor;
using namespace vax;

void MainView::updateUI(const vax::time::FrameTime& frameTime) {
    ImGui::SetNextWindowPos(ImGui::GetMainViewport()->GetWorkCenter(), ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(480, 0), ImGuiCond_Always);
    _beginInMainWindow(
        "VAX",
        ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoTitleBar
    );
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + 10.0f);
    ImGui::BeginDisabled();
    if (ImGui::Button("New Project", ImVec2(-1, 55))) {
    }
    ImGui::EndDisabled();
    ImGui::Spacing();
    if (ImGui::Button("Open Project", ImVec2(-1, 55))) {
        _openProjectDialog(nullptr);
    }
    ImGui::Spacing();
    if (ImGui::Button("Demo Projects", ImVec2(-1, 55))) {
        static const std::string demoProjectsPath = RELATIVE_PATH("demo_projects/");
        _openProjectDialog(demoProjectsPath.c_str());
    }
    ImGui::Spacing();
    if (ImGui::Button("Physics Engine Demo [will be removed]", ImVec2(-1, 55))) {
        _showPhysicsEngineDemo();
    }
    ImGui::Spacing();
    if (ImGui::Button("Grid World Demo [will be removed]", ImVec2(-1, 55))) {
        _showGridWorldDemo();
    }
    ImGui::End();
    MenuView::updateUI(frameTime);
    _openPickedProject();
}

void MainView::_showGridWorldDemo() {
    auto viewBuilder = _viewManager->viewBuilder();
    if (_viewManager) {
        _viewManager->pushView(viewBuilder.buildGridWorldView());
    }
}

void MainView::_showPhysicsEngineDemo() {
    auto viewBuilder = _viewManager->viewBuilder();
    if (_viewManager) {
        _viewManager->pushView(viewBuilder.buildPhysicsDemoMenuView());
    }
}

void MainView::_openProjectDialog(const char* defaultLocation) noexcept {
    SDL_ShowOpenFolderDialog(&MainView::_onProjectPicked, this, nullptr, defaultLocation, false);
}

void MainView::_openPickedProject() noexcept {
    std::optional<std::string> picked;
    {
        std::lock_guard lock(_pickedProjectMutex);
        picked = std::exchange(_pickedProject, std::nullopt);
    }
    if (!picked) {
        return;
    }
    std::filesystem::path projectDir(*picked);
    if (!projectDir.has_filename()) {
        projectDir = projectDir.parent_path();
    }
    if (!_isProjectDirectory(projectDir)) {
        _logger.warning("Rejected project folder: ", projectDir.string());
        if (_viewManager) {
            _viewManager->notifications().error(
                "Not a VAX project (no .vax file inside): " + projectDir.filename().string()
            );
        }
        return;
    }
    _logger.info("Open project: ", projectDir.string());
}

bool MainView::_isProjectDirectory(const std::filesystem::path& directory) noexcept {
    std::error_code ec;
    return std::filesystem::is_regular_file(directory / ".vax", ec);
}

void MainView::_onProjectPicked(void* userdata, const char* const* filelist, int) noexcept {
    if (filelist == nullptr || filelist[0] == nullptr) {
        return;
    }
    auto* self = static_cast<MainView*>(userdata);
    std::lock_guard lock(self->_pickedProjectMutex);
    self->_pickedProject = filelist[0];
}
