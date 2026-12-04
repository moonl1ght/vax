#pragma once

#include "debouncer.h"
#include "editorRenderer_old.h"
#include "frameProfiler.h"
#include "fullStatsView.h"
#include "systemInfo.h"
#include "view.h"

namespace vax::editor {
class StatsView final : public View {
  public:
    StatsView(vax::gfx::EditorRenderer_old& editorRenderer, vax::gfx::EditorRenderer* editorRenderer_new)
        : View(editorRenderer, editorRenderer_new)
        , _debouncer(std::chrono::milliseconds(500)) {
        _systemInfo = dev::SystemInfo();
        _fullStatsView = std::make_unique<FullStatsView>(editorRenderer, editorRenderer_new);
    };

    ~StatsView() = default;

    void updateUI(const vax::time::FrameTime& frameTime) override;

    void linkFrameProfiler(dev::FrameProfiler* frameProfiler) noexcept { _frameProfiler = frameProfiler; }

    bool isShown() const noexcept { return _isShown; }

    void setShown(bool isShown) noexcept { _isShown = isShown; }

    void linkRenderEngine(gfx::RenderEngine* renderEngine) noexcept { _fullStatsView->linkRenderEngine(renderEngine); }

    void linkAssetsLibrary(gfx::AssetsLibrary* assetsLibrary) noexcept {
        _fullStatsView->linkAssetsLibrary(assetsLibrary);
    }

  private:
    static constexpr ImVec2 SIZE = ImVec2(600.0f, 250.0f);

    bool _isShown = false;
    std::unique_ptr<FullStatsView> _fullStatsView;
    dev::SystemInfo _systemInfo;
    dev::FrameProfiler* _frameProfiler = nullptr;
    vax::core::Debouncer _debouncer;
    dev::SystemInfo::MemoryStats _memoryStats = dev::SystemInfo::MemoryStats();
    dev::SystemInfo::GPUStats _gpuStats = dev::SystemInfo::GPUStats();
    dev::FrameProfiler::FrameZoneInfo _frameInfo = dev::FrameProfiler::FrameZoneInfo();
    dev::FrameProfiler::FrameZoneInfo _frameWorkloadInfo = dev::FrameProfiler::FrameZoneInfo();

    void _showSystemInfo() const;

    void _showFrameInfo() const;

    void _showFrameResourcesInfo() const noexcept;

    void _updateStats();
};
} // namespace vax::editor