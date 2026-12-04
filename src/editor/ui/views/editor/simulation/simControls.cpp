#include "simControls.h"
#include "IconsFontAwesome6.h"
#include <imgui.h>

using namespace vax::editor;

void SimControls::update(const vax::time::FrameTime& frameTime) noexcept {
    _simulationState = _simulationEngine.get().getCurrentState();
    if (_simulationState == sim::SimulationEngine::State::RUNNING) {
        _elapsedTime += frameTime.deltaTimePrecise;
    }
}

void SimControls::showStatus() const {
    const long long totalMillis = std::chrono::duration_cast<std::chrono::milliseconds>(_elapsedTime).count();
    const long long minutes = totalMillis / 60'000;
    const long long seconds = (totalMillis / 1'000) % 60;
    const long long millis = totalMillis % 1'000;

    switch (_simulationState) {
    case sim::SimulationEngine::State::RUNNING:
        ImGui::TextDisabled("%s", "Running");
        break;
    case sim::SimulationEngine::State::PAUSED:
        ImGui::TextDisabled("%s", "Paused");
        break;
    case sim::SimulationEngine::State::NOT_STARTED:
        ImGui::TextDisabled("%s", "Not started");
        break;
    case sim::SimulationEngine::State::STOPPED:
        ImGui::TextDisabled("%s", "Stopped");
        break;
    }
    ImGui::SameLine();
    ImGui::Text(ICON_FA_CLOCK " %02lld:%02lld.%03lld", minutes, seconds, millis);
}

void SimControls::showRunButton(float width) {
    const ImVec2 size(width > 0.0f ? width : ImGui::GetContentRegionAvail().x, 0.0f);

    if (_simulationState == sim::SimulationEngine::State::STOPPED ||
        _simulationState == sim::SimulationEngine::State::NOT_STARTED) {
        if (ImGui::Button(ICON_FA_PLAY "##start", size)) {
            _simulationEngine.get().run(sim::SimulationEngine::LoopMode::CONTROLLABLE);
        }
    } else if (_simulationState == sim::SimulationEngine::State::RUNNING) {
        if (ImGui::Button(ICON_FA_PAUSE "##pause", size)) {
            _simulationEngine.get().pause();
        }
    } else if (_simulationState == sim::SimulationEngine::State::PAUSED) {
        if (ImGui::Button(ICON_FA_PLAY "##resume", size)) {
            _simulationEngine.get().resume();
        }
    }
}
