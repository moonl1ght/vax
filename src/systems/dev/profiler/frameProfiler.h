#pragma once

#include <chrono>
#include <cstddef>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "profiler.h"

namespace vax::dev {
class FrameProfiler final : public Profiler {
  public:
    struct Range final {
        int min = 0;
        int max = 0;
    };

    struct DurationRange final {
        std::chrono::steady_clock::duration min = std::chrono::steady_clock::duration::zero();
        std::chrono::steady_clock::duration max = std::chrono::steady_clock::duration::zero();
    };

    struct FrameZoneInfo final {
        std::chrono::steady_clock::duration duration = std::chrono::steady_clock::duration::zero();
        DurationRange durationRange;
    };

    struct FrameInfo {
        struct FrameStats final {
            int p99Fps = 0;
            int p95Fps = 0;
            Range fpsRange;
        };

        std::chrono::steady_clock::duration duration = std::chrono::steady_clock::duration::zero();
        int fps = 0;
        FrameStats frameStatsWindow;
        Range fpsRange;
        Range p95FpsRange;
        Range p99FpsRange;
    };

    FrameProfiler()
        : Profiler() {
        _windowFrameDurations.reserve(MAX_WINDOW_FRAMES);
    }

    ~FrameProfiler() = default;

    void beginFrameZone(const std::string& name);

    FrameZoneInfo endFrameZone(const std::string& name);

    std::optional<FrameZoneInfo> getFrameZoneInfo(const std::string& name) const;

    Profiler::TimePoint beginFrame() const noexcept;

    FrameInfo endFrame(const Profiler::TimePoint& startTime) noexcept;

    void resetWindowStats() noexcept;

    void resetAllTimeStats() noexcept;

  private:
    static constexpr std::chrono::seconds WINDOW_DURATION{1};
    static constexpr std::size_t MAX_WINDOW_FRAMES = 4096;

    std::unordered_map<std::string, FrameZoneInfo> _frameZoneInfos;

    std::vector<Profiler::Duration> _windowFrameDurations;
    Profiler::Duration _windowTime = Profiler::Duration::zero();
    FrameInfo::FrameStats _windowStats;

    Profiler::Duration _allTimeMinDuration = Profiler::Duration::max();
    Profiler::Duration _allTimeMaxDuration = Profiler::Duration::zero();
    bool _hasClosedWindow = false;
    Range _allTimeP95FpsRange;
    Range _allTimeP99FpsRange;

    bool _addFrameToWindow(Profiler::Duration duration) noexcept;

    void _addWindowToAllTime() noexcept;
};
} // namespace vax::dev