#include "simStatsView.h"
#include <chrono>
#include <imgui.h>

using namespace vax::editor;

void SimStatsView::updateUI(const vax::time::FrameTime& frameTime) {
    if (!_isShown) {
        return;
    }
    const ImGuiViewport* mainViewport = ImGui::GetMainViewport();

    ImGui::SetNextWindowPos(mainViewport->GetCenter(), ImGuiCond_FirstUseEver, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(480, 320), ImGuiCond_FirstUseEver);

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
    using float_milliseconds = std::chrono::duration<float, std::milli>;

    const auto& simulationStats = _simulationEngine.get().acquireSimulationStats();
    const auto& frameInfo = simulationStats.simulationFrameInfo;
    const float durationMs = float_milliseconds(frameInfo.duration).count();

    if (ImGui::BeginTabBar("SimStatsTabs")) {
        if (ImGui::BeginTabItem("Frame")) {
            ImGui::Text("Simulation frame: %.3f ms, FPS: %d", durationMs, frameInfo.fps);
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
}
