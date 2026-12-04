#pragma once

#include "buffer.h"
#include "debouncer.h"
#include "editorRenderer_old.h"
#include "frameProfiler.h"
#include "systemInfo.h"
#include "view.h"
#include <chrono>
#include <vector>

namespace vax::gfx {
class AssetsLibrary;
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

    void linkAssetsLibrary(gfx::AssetsLibrary* assetsLibrary) noexcept { _assetsLibrary = assetsLibrary; }

    void linkFrameProfiler(dev::FrameProfiler* frameProfiler) noexcept { _frameProfiler = frameProfiler; }

  private:
    struct BufferOwnerStats final {
        const char* owner;
        rhi::BufferStats stats;
    };

    bool _isShown = false;

    dev::SystemInfo _systemInfo;
    core::Debouncer _gpuStatsDebouncer = core::Debouncer(std::chrono::milliseconds(500));
    dev::SystemInfo::GPUStats _gpuStats;

    gfx::RenderEngine* _renderEngine = nullptr;

    gfx::AssetsLibrary* _assetsLibrary = nullptr;

    static constexpr float MIN_EDITOR_FPS = 50.0f;

    dev::FrameProfiler* _frameProfiler = nullptr;
    core::Debouncer _frameStatsDebouncer = core::Debouncer(std::chrono::milliseconds(250));
    std::vector<dev::FrameProfiler::FrameZoneInfo> _frameZoneInfos;
    std::chrono::steady_clock::time_point _currentFrameStart;
    std::chrono::steady_clock::time_point _previousFrameStart;

    void _showContents();

    void _showFrameTab();

    void _showResourcesTab();

    void _showTexturesTab();

    void _showBuffersTab();

    void _showAssetsTab();

    std::vector<BufferOwnerStats> _collectBufferStats();

    static const char* _bufferKindName(rhi::BufferStats::Kind kind) noexcept;
};

} // namespace vax::editor
