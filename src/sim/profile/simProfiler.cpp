#include "simProfiler.h"

using namespace vax;
using namespace vax::sim;

void SimProfiler::beginFrame() noexcept { _simulationFrameStartTime = _simulationFrameProfiler->beginFrame(); }

void SimProfiler::endFrame() noexcept {
    _simulationStats.simulationFrameInfo = _simulationFrameProfiler->endFrame(_simulationFrameStartTime);
    const float frameSeconds = std::chrono::duration<float>(_simulationStats.simulationFrameInfo.duration).count();
    _simulationStats.realTimeFactor = _simulationStats.fixedFps * frameSeconds;
    _simulationStatsTripleBuffer->write([&](auto& simStats, std::size_t index) { simStats = _simulationStats; });
}

const sim::SimulationStats& SimProfiler::acquireSimulationStats() noexcept {
    return _simulationStatsTripleBuffer->read();
}

void SimProfiler::beginFrameZone(const std::string& name, int depth) noexcept {
    _simulationFrameProfiler->beginFrameZone(name, depth);
    if (_frameZoneInfosIndex.find(name) == _frameZoneInfosIndex.end()) {
        _frameZoneInfosIndex[name] = _simulationStats.frameZoneInfos.size();
        _simulationStats.frameZoneInfos.emplace_back(dev::FrameProfiler::FrameZoneInfo{});
    } else {
        _simulationStats.frameZoneInfos[_frameZoneInfosIndex[name]].name = name;
    }
}

void SimProfiler::endFrameZone(const std::string& name) noexcept {
    auto frameZoneInfo = _simulationFrameProfiler->endFrameZone(name);
    _simulationStats.frameZoneInfos[_frameZoneInfosIndex[name]] = frameZoneInfo;
}

void SimProfiler::setLoopMode(SimulationConfig::Mode loopMode) noexcept { _simulationStats.loopMode = loopMode; }

void SimProfiler::setFixedFps(float fixedFps) noexcept { _simulationStats.fixedFps = fixedFps; }