#pragma once
#include <chrono>
#include <string>
#include <tracy/Tracy.hpp>
#include <unordered_map>

namespace vax::dev {
class Profiler {
  public:
    using TimePoint = std::chrono::steady_clock::time_point;
    using Duration = std::chrono::steady_clock::duration;

    Profiler() = default;
    virtual ~Profiler() = default;

    Profiler(const Profiler&) = delete;
    Profiler(Profiler&&) noexcept = default;
    Profiler& operator=(const Profiler&) = delete;
    Profiler& operator=(Profiler&&) noexcept = default;

    void begin(const std::string& name);

    Duration end(const std::string& name);

    TimePoint begin() const noexcept;

    Duration end(const TimePoint& startTime) const noexcept;

  protected:
    std::unordered_map<std::string, TimePoint> _startTimes;
    std::unordered_map<std::string, Duration> _durations;
};
} // namespace vax::dev