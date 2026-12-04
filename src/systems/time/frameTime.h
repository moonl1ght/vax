#pragma once

#include <chrono>
#include <cstdint>

namespace vax::time {

using Clock = std::chrono::steady_clock;

struct Timestamp final {
    static Timestamp now() noexcept {
        return Timestamp{std::chrono::duration_cast<std::chrono::nanoseconds>(Clock::now().time_since_epoch())};
    }

    constexpr int64_t asNanoseconds() const noexcept { return value.count(); }

    double asSeconds() const noexcept { return std::chrono::duration<double>(value).count(); }

    std::chrono::nanoseconds value = std::chrono::nanoseconds::zero();
};

struct FrameTime final {
    static FrameTime fromDeltaTime(const Timestamp& currentTimestamp, const Timestamp& previousTimestamp) {
        const auto diff = std::chrono::duration_cast<std::chrono::nanoseconds>(
            currentTimestamp.value - previousTimestamp.value
        );
        return FrameTime{.timestamp = currentTimestamp, .deltaTime = Timestamp{diff}};
    };

    Timestamp timestamp;
    Timestamp deltaTime;
};
} // namespace vax::time