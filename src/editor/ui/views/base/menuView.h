#pragma once

#include "IconsFontAwesome6.h"
#include "editorRenderer_old.h"
#include "frameProfiler.h"
#include "settingsView.h"
#include "simSettingsView.h"
#include "simStatsView.h"
#include "statsView.h"
#include "view.h"
#include <algorithm>
#include <imgui.h>
#include <imgui_internal.h>

namespace vax::editor {
class MenuView : public View {
  public:
    struct MenuItem final {
        std::string name;
        bool isShown;
        std::function<void()> onToggle;
    };

    MenuView(vax::gfx::EditorRenderer_old& editorRenderer, vax::gfx::EditorRenderer* editorRenderer_new)
        : View(editorRenderer, editorRenderer_new) {
        _statsView = std::make_unique<StatsView>(editorRenderer, editorRenderer_new);
        _settingsView = std::make_unique<SettingsView>(editorRenderer, editorRenderer_new);
        _frameProfiler = std::make_unique<dev::FrameProfiler>();
        _statsView->linkFrameProfiler(_frameProfiler.get());
    }

    MenuView(const MenuView& other) = delete;
    MenuView& operator=(const MenuView& other) = delete;
    MenuView(MenuView&& other) noexcept = delete;
    MenuView& operator=(MenuView&& other) noexcept = delete;

    ~MenuView() override {
        _editorRenderer.get().unlinkFrameProfiler(_frameProfiler.get());
        if (_editorRenderer_new) {
            _editorRenderer_new->unlinkFrameProfiler(_frameProfiler.get());
        }
    }

    void updateUI(const vax::time::FrameTime& frameTime) override {
        _showMenuBar();
        _showDockSpace();
        if (_isMenuLocked()) {
            return;
        }
        _statsView->updateUI(frameTime);
        _settingsView->updateUI(frameTime);
    }

    void viewWillShow() override {
        _editorRenderer.get().linkFrameProfiler(_frameProfiler.get());
        if (_editorRenderer_new) {
            _editorRenderer_new->linkFrameProfiler(_frameProfiler.get());
        }
        View::viewWillShow();
    }

    void linkRenderEngine(gfx::RenderEngine* renderEngine) noexcept { _statsView->linkRenderEngine(renderEngine); }

  protected:
    std::unique_ptr<StatsView> _statsView;
    std::unique_ptr<SettingsView> _settingsView;
    std::unique_ptr<dev::FrameProfiler> _frameProfiler;

    std::vector<MenuItem> _menuItems;

    virtual void _showMenuBarItems() {}

    virtual bool _isClosable() const { return true; }

    virtual bool _isMenuLocked() const { return false; }

    virtual bool _isCloseEnabled() const { return true; }

    virtual void _onClose();

  private:
    static constexpr float DOCK_RIGHT_RATIO = 0.28f;

    float _menuBarRightBlockWidth = 0.0f;

    void _showDockSpace() {
        const ImGuiViewport* viewport = ImGui::GetMainViewport();
        const ImGuiID dockSpaceId = ImGui::GetID("EditorDockSpace");
        constexpr ImGuiDockNodeFlags flags =
            ImGuiDockNodeFlags_PassthruCentralNode | ImGuiDockNodeFlags_NoDockingOverCentralNode;

        if (ImGui::DockBuilderGetNode(dockSpaceId) == nullptr) {
            ImGui::DockBuilderAddNode(dockSpaceId, flags | ImGuiDockNodeFlags_DockSpace);
            ImGui::DockBuilderSetNodeSize(dockSpaceId, viewport->WorkSize);

            ImGui::DockBuilderFinish(dockSpaceId);
        }

        ImGui::DockSpaceOverViewport(dockSpaceId, viewport, flags);
    }

    void _showMenuBar() {
        if (!ImGui::BeginMainMenuBar()) {
            return;
        }

        const bool isLocked = _isMenuLocked();

        if (!isLocked) {
            for (const auto& item : _menuItems) {
                if (ImGui::MenuItem(item.name.c_str(), nullptr, item.isShown)) {
                    item.onToggle();
                }
                ImGui::Separator();
            }
            _showMenuBarItems();
        }

        const float rightBlockX = ImGui::GetWindowWidth() - _menuBarRightBlockWidth - ImGui::GetStyle().ItemSpacing.x;
        ImGui::SetCursorPosX(std::max(ImGui::GetCursorPosX(), rightBlockX));
        const float rightBlockStartX = ImGui::GetCursorScreenPos().x;
        bool hasRightBlockItems = false;
        if (!isLocked) {
            if (ImGui::MenuItem("Stats", nullptr, _statsView->isShown())) {
                _statsView->setShown(!_statsView->isShown());
            }
            ImGui::Separator();
            if (ImGui::MenuItem(ICON_FA_GEAR "##settings", nullptr, _settingsView->isShown())) {
                _settingsView->setShown(!_settingsView->isShown());
            }
            ImGui::SetItemTooltip("Settings");
            hasRightBlockItems = true;
        }
        if (_isClosable()) {
            if (hasRightBlockItems) {
                ImGui::Separator();
            }
            if (ImGui::MenuItem(ICON_FA_XMARK "##close", nullptr, false, _isCloseEnabled())) {
                _onClose();
            }
            hasRightBlockItems = true;
        }
        _menuBarRightBlockWidth = hasRightBlockItems ? ImGui::GetItemRectMax().x - rightBlockStartX : 0.0f;
        ImGui::EndMainMenuBar();
    }
};
} // namespace vax::editor