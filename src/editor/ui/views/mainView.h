#pragma once

#include "logger.h"
#include "menuView.h"
#include <SDL3/SDL_dialog.h>
#include <filesystem>
#include <mutex>
#include <optional>
#include <string>

namespace vax::editor {
class MainView final : public MenuView {
  public:
    MainView(vax::gfx::EditorRenderer_old& editorRenderer)
        : MenuView(editorRenderer, nullptr) {};

    ~MainView() override = default;

    MainView(const MainView& other) = delete;
    MainView& operator=(const MainView& other) = delete;
    MainView(MainView&& other) noexcept = delete;
    MainView& operator=(MainView&& other) noexcept = delete;

    void updateUI(const vax::time::FrameTime& frameTime) override;

  protected:
    bool _isClosable() const override { return false; }

  private:
    dev::Logger _logger = dev::Logger("MainView");

    std::mutex _pickedProjectMutex;
    std::optional<std::string> _pickedProject;

    void _showGridWorldDemo();

    void _openProjectDialog(const char* defaultLocation) noexcept;

    void _openPickedProject() noexcept;

    static bool _isProjectDirectory(const std::filesystem::path& directory) noexcept;

    static void SDLCALL _onProjectPicked(void* userdata, const char* const* filelist, int filter) noexcept;

    void _openProject(std::string& projectPath) noexcept;
};
} // namespace vax::editor