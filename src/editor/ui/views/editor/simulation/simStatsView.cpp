#include "simStatsView.h"
#include <algorithm>
#include <array>
#include <chrono>
#include <cstddef>
#include <imgui.h>
#include <string>

using namespace vax::editor;

namespace {

float toMs(std::chrono::steady_clock::duration duration) noexcept {
    return std::chrono::duration<float, std::milli>(duration).count();
}

ImU32 zoneColor(std::size_t zoneIndex) noexcept {
    constexpr std::array<ImU32, 8> palette = {
        IM_COL32(86, 156, 214, 255),
        IM_COL32(78, 201, 176, 255),
        IM_COL32(220, 160, 90, 255),
        IM_COL32(197, 134, 192, 255),
        IM_COL32(215, 186, 125, 255),
        IM_COL32(106, 153, 85, 255),
        IM_COL32(206, 145, 120, 255),
        IM_COL32(156, 220, 254, 255),
    };
    return palette[zoneIndex % palette.size()];
}

constexpr ImGuiTableFlags TABLE_FLAGS =
    ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_SizingStretchSame;

} // namespace

void SimStatsView::updateUI(const vax::time::FrameTime& frameTime) {
    if (!_isShown) {
        return;
    }
    const ImGuiViewport* mainViewport = ImGui::GetMainViewport();

    ImGui::SetNextWindowPos(mainViewport->GetCenter(), ImGuiCond_FirstUseEver, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(800, 600), ImGuiCond_FirstUseEver);

    ImGuiWindowClass windowClass;
    windowClass.ViewportFlagsOverrideSet = ImGuiViewportFlags_NoAutoMerge;
    ImGui::SetNextWindowClass(&windowClass);

    constexpr ImGuiWindowFlags flags =
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoDocking;
    if (ImGui::Begin("Simulation stats", &_isShown, flags)) {
        _showContents();
    }
    ImGui::End();
}

void SimStatsView::_showContents() {
    auto& simControls = _simControls.get();
    if (simControls.getState() == sim::SimulationEngine::State::RUNNING) {
        _statsDebouncer.execute([this]() { _stats = _simulationEngine.get().acquireSimulationStats(); });
    }

    simControls.showStatus();
    ImGui::SameLine();
    constexpr float runButtonWidth = 60.0f;
    ImGui::SetCursorPosX(std::max(ImGui::GetContentRegionMax().x - runButtonWidth, ImGui::GetCursorPosX()));
    simControls.showRunButton(runButtonWidth);
    ImGui::Separator();

    const auto& frameInfo = _stats.simulationFrameInfo;
    ImGui::Text("Simulation frame: %.3f ms, FPS: %d", toMs(frameInfo.duration), frameInfo.fps);
    ImGui::Separator();

    if (ImGui::BeginTabBar("SimStatsTabs")) {
        if (ImGui::BeginTabItem("Frame")) {
            _showFrameStats();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Zones")) {
            _showZones();
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
}

void SimStatsView::_showFrameStats() const {
    const auto& frameInfo = _stats.simulationFrameInfo;
    const auto& window = frameInfo.frameStatsWindow;

    if (ImGui::BeginTable("SimFrameStats", 3, TABLE_FLAGS)) {
        ImGui::TableSetupColumn("FPS", ImGuiTableColumnFlags_WidthStretch, 1.0f);
        ImGui::TableSetupColumn("Window", ImGuiTableColumnFlags_WidthStretch, 1.0f);
        ImGui::TableSetupColumn("All time (min / max)", ImGuiTableColumnFlags_WidthStretch, 1.5f);
        ImGui::TableHeadersRow();

        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::TextUnformatted("Min / Max");
        ImGui::TableNextColumn();
        ImGui::Text("%d / %d", window.fpsRange.min, window.fpsRange.max);
        ImGui::TableNextColumn();
        ImGui::Text("%d / %d", frameInfo.fpsRange.min, frameInfo.fpsRange.max);

        const auto row = [](const char* label, int windowValue, const dev::FrameProfiler::Range& allTime) {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(label);
            ImGui::TableNextColumn();
            ImGui::Text("%d", windowValue);
            ImGui::TableNextColumn();
            ImGui::Text("%d / %d", allTime.min, allTime.max);
        };
        row("P95", window.p95Fps, frameInfo.p95FpsRange);
        row("P99", window.p99Fps, frameInfo.p99FpsRange);

        ImGui::EndTable();
    }
}

void SimStatsView::_showZones() const {
    const float frameMs = toMs(_stats.simulationFrameInfo.duration);
    const auto& zones = _stats.frameZoneInfos;
    if (frameMs <= 0.0f || zones.empty()) {
        ImGui::TextDisabled("No zones recorded");
        return;
    }

    constexpr float barHeight = 36.0f;
    constexpr float barRounding = 6.0f;
    constexpr float zoneRounding = 4.0f;
    constexpr float zoneGap = 1.0f;
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const float width = std::max(ImGui::GetContentRegionAvail().x, 1.0f);
    ImGui::InvisibleButton("##simZonesTimeline", ImVec2(width, barHeight));

    ImDrawList* drawList = ImGui::GetWindowDrawList();
    drawList->AddRectFilled(
        origin, ImVec2(origin.x + width, origin.y + barHeight), IM_COL32(45, 45, 48, 255), barRounding
    );

    const auto toX = [&](float ms) { return origin.x + width * std::clamp(ms / frameMs, 0.0f, 1.0f); };

    float offsetMs = 0.0f;
    std::size_t zoneIndex = 0;
    for (const auto& [name, zoneInfo] : zones) {
        const float durationMs = toMs(zoneInfo.duration);
        const float x0 = toX(offsetMs);
        const float x1 = std::max(toX(offsetMs + durationMs), x0 + 1.0f);
        offsetMs += durationMs;

        const ImVec2 zoneMin(x0, origin.y);
        const ImVec2 zoneMax(std::max(x1 - zoneGap, x0 + 1.0f), origin.y + barHeight);
        drawList->AddRectFilled(zoneMin, zoneMax, zoneColor(zoneIndex), zoneRounding);
        ++zoneIndex;

        const ImVec2 textSize = ImGui::CalcTextSize(name.c_str());
        if (textSize.x + 6.0f <= x1 - x0) {
            drawList->AddText(
                ImVec2(x0 + 3.0f, origin.y + (barHeight - textSize.y) * 0.5f), IM_COL32(20, 20, 20, 255), name.c_str()
            );
        }

        if (ImGui::IsMouseHoveringRect(zoneMin, zoneMax)) {
            ImGui::SetTooltip("%s\n%.3f ms (%.1f%% of frame)", name.c_str(), durationMs, 100.0f * durationMs / frameMs);
        }
    }

    if (ImGui::BeginTable("SimZones", 5, TABLE_FLAGS)) {
        ImGui::TableSetupColumn("Zone", ImGuiTableColumnFlags_WidthStretch, 2.0f);
        ImGui::TableSetupColumn("ms", ImGuiTableColumnFlags_WidthStretch, 1.0f);
        ImGui::TableSetupColumn("% of frame", ImGuiTableColumnFlags_WidthStretch, 1.0f);
        ImGui::TableSetupColumn("Min ms", ImGuiTableColumnFlags_WidthStretch, 1.0f);
        ImGui::TableSetupColumn("Max ms", ImGuiTableColumnFlags_WidthStretch, 1.0f);
        ImGui::TableHeadersRow();

        float trackedMs = 0.0f;
        std::size_t zoneIndex = 0;
        for (const auto& [name, zoneInfo] : zones) {
            const float durationMs = toMs(zoneInfo.duration);
            trackedMs += durationMs;

            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::ColorButton(
                "##zoneColor",
                ImGui::ColorConvertU32ToFloat4(zoneColor(zoneIndex++)),
                ImGuiColorEditFlags_NoTooltip,
                ImVec2(10.0f, 10.0f)
            );
            ImGui::SameLine();
            ImGui::TextUnformatted(name.c_str());
            ImGui::TableNextColumn();
            ImGui::Text("%.3f", durationMs);
            ImGui::TableNextColumn();
            ImGui::Text("%.1f", 100.0f * durationMs / frameMs);
            ImGui::TableNextColumn();
            ImGui::Text("%.3f", toMs(zoneInfo.durationRange.min));
            ImGui::TableNextColumn();
            ImGui::Text("%.3f", toMs(zoneInfo.durationRange.max));
        }

        const float untrackedMs = std::max(frameMs - trackedMs, 0.0f);
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::TextDisabled("untracked");
        ImGui::TableNextColumn();
        ImGui::TextDisabled("%.3f", untrackedMs);
        ImGui::TableNextColumn();
        ImGui::TextDisabled("%.1f", 100.0f * untrackedMs / frameMs);

        ImGui::EndTable();
    }
}
