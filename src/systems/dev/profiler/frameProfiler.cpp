#include "frameProfiler.h"

#include <algorithm>
#include <cmath>
#include <utility>

using namespace vax::dev;

int _toFps(Profiler::Duration duration) noexcept {
    const auto seconds = std::chrono::duration<float>(duration).count();
    return seconds > 0.0f ? static_cast<int>(1.0f / seconds) : -1;
}

void FrameProfiler::beginFrameZone(const std::string& name, int depth) noexcept {
    Profiler::begin(name);
    const auto level = static_cast<std::size_t>(std::clamp(depth, 0, static_cast<int>(MAX_ZONE_DEPTH) - 1));
    auto [it, inserted] = _frameZoneInfos[level].try_emplace(name);
    auto& zoneInfo = it->second;
    if (inserted) {
        zoneInfo.name = name;
        zoneInfo.depth = static_cast<int>(level);
    }
    zoneInfo.start = _startTimes.at(name);
}

FrameProfiler::FrameZoneInfo FrameProfiler::endFrameZone(const std::string& name) noexcept {
    const auto duration = Profiler::end(name);
    FrameZoneInfo* zoneInfo = _findFrameZone(name);
    if (zoneInfo == nullptr) {
        zoneInfo = &_frameZoneInfos.front().try_emplace(name, FrameZoneInfo{.name = name}).first->second;
    }

    zoneInfo->duration = duration;
    const bool isFirstMeasurement = zoneInfo->durationRange.max == Profiler::Duration::zero();
    zoneInfo->durationRange = isFirstMeasurement ? DurationRange{.min = duration, .max = duration}
                                                 : DurationRange{
                                                   .min = std::min(zoneInfo->durationRange.min, duration),
                                                   .max = std::max(zoneInfo->durationRange.max, duration),
                                                   };
    return *zoneInfo;
}

std::optional<FrameProfiler::FrameZoneInfo> FrameProfiler::getFrameZoneInfo(const std::string& name) const noexcept {
    const FrameZoneInfo* zoneInfo = _findFrameZone(name);
    if (zoneInfo == nullptr) {
        return std::nullopt;
    }
    return *zoneInfo;
}

FrameProfiler::FrameZoneInfo* FrameProfiler::_findFrameZone(const std::string& name) noexcept {
    return const_cast<FrameZoneInfo*>(std::as_const(*this)._findFrameZone(name));
}

const FrameProfiler::FrameZoneInfo* FrameProfiler::_findFrameZone(const std::string& name) const noexcept {
    for (const auto& levelZones : _frameZoneInfos) {
        if (auto it = levelZones.find(name); it != levelZones.end()) {
            return &it->second;
        }
    }
    return nullptr;
}

Profiler::TimePoint FrameProfiler::beginFrame() const noexcept { return Profiler::begin(); }

FrameProfiler::FrameInfo FrameProfiler::endFrame(const Profiler::TimePoint& startTime) noexcept {
    auto duration = Profiler::end(startTime);
    FrameInfo frameInfo{duration, _toFps(duration)};
    _allTimeMinDuration = std::min(_allTimeMinDuration, duration);
    _allTimeMaxDuration = std::max(_allTimeMaxDuration, duration);
    if (_addFrameToWindow(startTime + duration, duration)) {
        _addWindowToAllTime();
    }

    frameInfo.frameStatsWindow = _windowStats;
    frameInfo.fpsRange = {.min = _toFps(_allTimeMaxDuration), .max = _toFps(_allTimeMinDuration)};
    frameInfo.p95FpsRange = _allTimeP95FpsRange;
    frameInfo.p99FpsRange = _allTimeP99FpsRange;
    return frameInfo;
}

void FrameProfiler::resetWindowStats() noexcept {
    _windowFrameDurations.clear();
    _windowStats = {};
}

void FrameProfiler::resetAllTimeStats() noexcept {
    _allTimeMinDuration = Profiler::Duration::max();
    _allTimeMaxDuration = Profiler::Duration::zero();
    _hasClosedWindow = false;
    _allTimeP95FpsRange = {};
    _allTimeP99FpsRange = {};
    for (auto& levelZones : _frameZoneInfos) {
        for (auto& [name, zoneInfo] : levelZones) {
            zoneInfo.durationRange = {.min = zoneInfo.duration, .max = zoneInfo.duration};
        }
    }
}

bool FrameProfiler::_addFrameToWindow(Profiler::TimePoint frameEnd, Profiler::Duration duration) noexcept {
    if (_windowFrameDurations.empty()) {
        _windowStart = frameEnd - duration;
    }
    _windowFrameDurations.push_back(duration);
    if (frameEnd - _windowStart < WINDOW_DURATION && _windowFrameDurations.size() < MAX_WINDOW_FRAMES) {
        return false;
    }

    const auto count = _windowFrameDurations.size();
    const auto begin = _windowFrameDurations.begin();
    const auto end = _windowFrameDurations.end();

    const auto rank = [count](double percentile) {
        const auto r = static_cast<std::size_t>(std::ceil(percentile * static_cast<double>(count)));
        return static_cast<std::ptrdiff_t>(std::clamp<std::size_t>(r, 1, count) - 1);
    };
    const auto p95It = begin + rank(0.95);
    const auto p99It = begin + rank(0.99);

    const auto [minIt, maxIt] = std::minmax_element(begin, end);
    _windowStats.fpsRange = {.min = _toFps(*maxIt), .max = _toFps(*minIt)};
    std::nth_element(begin, p95It, end);
    _windowStats.p95Fps = _toFps(*p95It);
    std::nth_element(p95It, p99It, end);
    _windowStats.p99Fps = _toFps(*p99It);

    _windowFrameDurations.clear();
    return true;
}

void FrameProfiler::_addWindowToAllTime() noexcept {
    const auto extend = [this](Range& range, int value) {
        range = _hasClosedWindow ? Range{.min = std::min(range.min, value), .max = std::max(range.max, value)}
                                 : Range{.min = value, .max = value};
    };
    extend(_allTimeP95FpsRange, _windowStats.p95Fps);
    extend(_allTimeP99FpsRange, _windowStats.p99Fps);
    _hasClosedWindow = true;
}
