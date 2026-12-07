#include "simStatsView.h"
#include "frameTimeline.h"
#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <imgui.h>
#include <string>

using namespace vax::editor;

namespace {

float toMs(std::chrono::steady_clock::duration duration) noexcept {
    return std::chrono::duration<float, std::milli>(duration).count();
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
    ImGui::SetNextWindowSize(ImVec2(1200, 800), ImGuiCond_FirstUseEver);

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
    _showLoopMode();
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

void SimStatsView::_showLoopMode() const {
    const ImVec4 green(0.42f, 0.80f, 0.45f, 1.0f);
    const ImVec4 yellow(0.90f, 0.75f, 0.30f, 1.0f);
    const ImVec4 red(0.90f, 0.35f, 0.35f, 1.0f);
    const auto separator = []() {
        ImGui::SameLine();
        ImGui::TextDisabled("|");
        ImGui::SameLine();
    };

    switch (_stats.loopMode) {
    case sim::SimulationConfig::Mode::LOCKED: {
        const float load = _stats.realTimeFactor;
        ImGui::Text("Mode: Locked");
        separator();
        ImGui::Text("Max: %d Hz", static_cast<int>(_stats.fixedFps));
        separator();
        const ImVec4 loadColor = load > 1.0f ? red : load >= 0.85f ? yellow : green;
        ImGui::TextColored(loadColor, "Load: %.0f%%", 100.0f * load);
        if (load > 1.0f) {
            separator();
            ImGui::TextColored(red, "Real time speed: %.2fx", 1.0f / load);
        }
        break;
    }
    case sim::SimulationConfig::Mode::UNLOCKED: {
        const float rtf = _stats.realTimeFactor;
        ImGui::Text("Mode: Unlocked");
        separator();
        const ImVec4 rtfColor = rtf > 0.95f ? red : rtf >= 0.85f ? yellow : green;
        ImGui::TextColored(rtfColor, "RTF: %.2f", rtf);
        break;
    }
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

    const bool isLocked = _stats.loopMode == sim::SimulationConfig::Mode::LOCKED && _stats.fixedFps > 0.0f;
    const float budgetMs = isLocked ? 1000.0f / _stats.fixedFps : frameMs;
    const float percentBaseMs = isLocked ? budgetMs : frameMs;
    const char* percentLabel = isLocked ? "% of budget" : "% of frame";

    FrameTimeline::Options timelineOptions;
    if (isLocked) {
        timelineOptions.budget =
            std::chrono::duration_cast<FrameTimeline::Duration>(std::chrono::duration<float, std::milli>(budgetMs));
    }
    FrameTimeline::draw("##simZonesTimeline", zones, _stats.simulationFrameInfo.duration, timelineOptions);

    if (ImGui::BeginTable("SimZones", 5, TABLE_FLAGS)) {
        ImGui::TableSetupColumn("Zone", ImGuiTableColumnFlags_WidthStretch, 2.0f);
        ImGui::TableSetupColumn("ms", ImGuiTableColumnFlags_WidthStretch, 1.0f);
        ImGui::TableSetupColumn(percentLabel, ImGuiTableColumnFlags_WidthStretch, 1.0f);
        ImGui::TableSetupColumn("Min ms", ImGuiTableColumnFlags_WidthStretch, 1.0f);
        ImGui::TableSetupColumn("Max ms", ImGuiTableColumnFlags_WidthStretch, 1.0f);
        ImGui::TableHeadersRow();

        float trackedMs = 0.0f;
        std::size_t zoneIndex = 0;
        for (const auto& zone : zones) {
            const float durationMs = toMs(zone.duration);
            trackedMs += durationMs;

            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::Text("%*s", zone.depth * 2, "");
            ImGui::SameLine(0.0f, 0.0f);
            ImGui::PushID(zone.name.c_str());
            ImGui::ColorButton(
                "##zoneColor",
                ImGui::ColorConvertU32ToFloat4(FrameTimeline::zoneColor(zoneIndex++)),
                ImGuiColorEditFlags_NoTooltip,
                ImVec2(10.0f, 10.0f)
            );
            ImGui::PopID();
            ImGui::SameLine();
            ImGui::TextUnformatted(zone.name.c_str());
            ImGui::TableNextColumn();
            ImGui::Text("%.3f", durationMs);
            ImGui::TableNextColumn();
            ImGui::Text("%.1f", 100.0f * durationMs / percentBaseMs);
            ImGui::TableNextColumn();
            ImGui::Text("%.3f", toMs(zone.durationRange.min));
            ImGui::TableNextColumn();
            ImGui::Text("%.3f", toMs(zone.durationRange.max));
        }

        const float untrackedMs = std::max(frameMs - trackedMs, 0.0f);
        ImGui::TableNextRow();
        ImGui::TableNextColumn();
        ImGui::TextDisabled("untracked");
        ImGui::TableNextColumn();
        ImGui::TextDisabled("%.3f", untrackedMs);
        ImGui::TableNextColumn();
        ImGui::TextDisabled("%.1f", 100.0f * untrackedMs / percentBaseMs);

        if (isLocked) {
            const bool overBudget = frameMs > budgetMs;
            const float restMs = std::abs(budgetMs - frameMs);
            const ImVec4 restColor = overBudget ? ImVec4(0.90f, 0.35f, 0.35f, 1.0f) : ImVec4(0.42f, 0.80f, 0.45f, 1.0f);
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::TextColored(restColor, "%s", overBudget ? "over budget" : "free");
            ImGui::TableNextColumn();
            ImGui::TextColored(restColor, "%.3f", restMs);
            ImGui::TableNextColumn();
            ImGui::TextColored(restColor, "%.1f", 100.0f * restMs / budgetMs);
        }

        ImGui::EndTable();
    }
}
