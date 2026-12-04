#pragma once

#include "frameProfiler.h"
#include <chrono>
#include <cstddef>
#include <imgui.h>
#include <optional>
#include <vector>

namespace vax::editor {

struct FrameTimeline final {
    using Duration = std::chrono::steady_clock::duration;

    struct Options final {
        float height = 64.0f;
        std::optional<Duration> budget;
    };

    static void draw(
        const char* id,
        const std::vector<dev::FrameProfiler::FrameZoneInfo>& zones,
        Duration frameDuration,
        const Options& options
    );

    static void
    draw(const char* id, const std::vector<dev::FrameProfiler::FrameZoneInfo>& zones, Duration frameDuration) {
        draw(id, zones, frameDuration, Options{});
    }

    static ImU32 zoneColor(std::size_t zoneIndex) noexcept;
};

} // namespace vax::editor
