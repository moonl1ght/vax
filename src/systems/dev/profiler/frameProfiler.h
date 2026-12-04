#pragma once

#include <array>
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
        std::string name;
        std::chrono::steady_clock::time_point start;
        std::chrono::steady_clock::duration duration = std::chrono::steady_clock::duration::zero();
        DurationRange durationRange;
        int depth = 0;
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

    static constexpr std::size_t MAX_ZONE_DEPTH = 10;

    using FrameZoneLevels = std::array<std::unordered_map<std::string, FrameZoneInfo>, MAX_ZONE_DEPTH>;

    FrameProfiler()
        : Profiler() {
        _windowFrameDurations.reserve(MAX_WINDOW_FRAMES);
    }

    ~FrameProfiler() = default;

    void beginFrameZone(const std::string& name, int depth = 0) noexcept;

    FrameZoneInfo endFrameZone(const std::string& name) noexcept;

    std::optional<FrameZoneInfo> getFrameZoneInfo(const std::string& name) const noexcept;

    const FrameZoneLevels& getFrameZoneInfos() const noexcept { return _frameZoneInfos; }

    Profiler::TimePoint beginFrame() const noexcept;

    FrameInfo endFrame(const Profiler::TimePoint& startTime) noexcept;

    void resetWindowStats() noexcept;

    void resetAllTimeStats() noexcept;

  private:
    static constexpr std::chrono::seconds WINDOW_DURATION{1};
    static constexpr std::size_t MAX_WINDOW_FRAMES = 4096;

    FrameZoneLevels _frameZoneInfos;

    std::vector<Profiler::Duration> _windowFrameDurations;
    Profiler::TimePoint _windowStart{};
    FrameInfo::FrameStats _windowStats;

    Profiler::Duration _allTimeMinDuration = Profiler::Duration::max();
    Profiler::Duration _allTimeMaxDuration = Profiler::Duration::zero();
    bool _hasClosedWindow = false;
    Range _allTimeP95FpsRange;
    Range _allTimeP99FpsRange;

    bool _addFrameToWindow(Profiler::TimePoint frameEnd, Profiler::Duration duration) noexcept;

    void _addWindowToAllTime() noexcept;

    FrameZoneInfo* _findFrameZone(const std::string& name) noexcept;

    const FrameZoneInfo* _findFrameZone(const std::string& name) const noexcept;
};
} // namespace vax::dev