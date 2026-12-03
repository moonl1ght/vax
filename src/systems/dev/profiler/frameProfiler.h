#pragma once

#include "profiler.h"

namespace vax::dev {
class FrameProfiler final : public Profiler {
  public:
    struct FrameInfo {
        std::chrono::steady_clock::duration duration = std::chrono::steady_clock::duration::zero();
        int fps = 0;
    };

    FrameProfiler()
        : Profiler() {}

    ~FrameProfiler() = default;

    void beginFrameZone(const std::string& name);

    FrameInfo endFrameZone(const std::string& name);

    std::optional<FrameInfo> getFrameZoneInfo(const std::string& name) const;

    void beginFrame(const std::string& name) noexcept;

    FrameInfo endFrame(const std::string& name) noexcept;

  private:
    std::unordered_map<std::string, FrameInfo> _frameZoneInfos;
};
} // namespace vax::dev