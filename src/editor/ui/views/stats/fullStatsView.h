#pragma once

#include "editorRenderer_old.h"
#include "view.h"

namespace vax::gfx {
class RenderEngine;
} // namespace vax::gfx

namespace vax::editor {

class FullStatsView final : public View {
  public:
    FullStatsView(vax::gfx::EditorRenderer_old& editorRenderer, vax::gfx::EditorRenderer* editorRenderer_new)
        : View(editorRenderer, editorRenderer_new) {}

    ~FullStatsView() override = default;

    FullStatsView(const FullStatsView& other) = delete;
    FullStatsView(FullStatsView&& other) noexcept = delete;
    FullStatsView& operator=(const FullStatsView& other) = delete;
    FullStatsView& operator=(FullStatsView&& other) noexcept = delete;

    void updateUI(const vax::time::FrameTime& frameTime) override;

    bool isShown() const noexcept { return _isShown; }

    void setShown(bool isShown) noexcept { _isShown = isShown; }

    void linkRenderEngine(gfx::RenderEngine* renderEngine) noexcept { _renderEngine = renderEngine; }

  private:
    bool _isShown = false;

    gfx::RenderEngine* _renderEngine = nullptr;

    void _showContents();

    void _showResourcesTab();
};

} // namespace vax::editor
