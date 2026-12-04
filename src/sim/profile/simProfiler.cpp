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

void SimProfiler::beginFrameZone(const std::string& name) noexcept {
    _simulationFrameProfiler->beginFrameZone(name);
    if (_frameZoneInfosIndex.find(name) == _frameZoneInfosIndex.end()) {
        _frameZoneInfosIndex[name] = _simulationStats.frameZoneInfos.size();
        _simulationStats.frameZoneInfos.push_back(std::make_pair(name, dev::FrameProfiler::FrameZoneInfo{}));
    } else {
        _simulationStats.frameZoneInfos[_frameZoneInfosIndex[name]].second = dev::FrameProfiler::FrameZoneInfo{};
    }
}

void SimProfiler::endFrameZone(const std::string& name) noexcept {
    auto frameZoneInfo = _simulationFrameProfiler->endFrameZone(name);
    _simulationStats.frameZoneInfos[_frameZoneInfosIndex[name]].second = frameZoneInfo;
}

void SimProfiler::setLoopMode(SimulationConfig::Mode loopMode) noexcept { _simulationStats.loopMode = loopMode; }

void SimProfiler::setFixedFps(float fixedFps) noexcept { _simulationStats.fixedFps = fixedFps; }