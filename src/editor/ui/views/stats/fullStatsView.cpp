#include <imgui.h>

#include "fullStatsView.h"
#include "renderEngine.h"

using namespace vax;
using namespace vax::editor;

void FullStatsView::updateUI(const vax::time::FrameTime& frameTime) {
    if (!_isShown) {
        return;
    }
    const ImGuiViewport* mainViewport = ImGui::GetMainViewport();

    ImGui::SetNextWindowPos(mainViewport->GetCenter(), ImGuiCond_FirstUseEver, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowSize(ImVec2(640, 480), ImGuiCond_FirstUseEver);

    ImGuiWindowClass windowClass;
    windowClass.ViewportFlagsOverrideSet = ImGuiViewportFlags_NoAutoMerge;
    ImGui::SetNextWindowClass(&windowClass);

    constexpr ImGuiWindowFlags flags =
        ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoDocking;
    if (ImGui::Begin("Full stats", &_isShown, flags)) {
        _showContents();
    }
    ImGui::End();
}

void FullStatsView::_showContents() {
    if (ImGui::BeginTabBar("FullStatsTabs")) {
        if (ImGui::BeginTabItem("Resources")) {
            _showResourcesTab();
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
}

void FullStatsView::_showResourcesTab() {
    if (_renderEngine) {
        const auto& descriptorRegistry = _renderEngine->getVkEngine().pipelineManager->descriptorRegistry();
        ImGui::Text("Descriptor registry state:");
        ImGui::Text("Storage textures: %u", descriptorRegistry.stats().storageTextures);
        ImGui::Text("Sampled textures: %d", descriptorRegistry.stats().sampledTextures);
        ImGui::Text("Storage buffers: %d", descriptorRegistry.stats().storageBuffers);
        ImGui::Text("Samplers: %d", descriptorRegistry.stats().samplers);
        ImGui::Separator();
        ImGui::Text("Textures: %u", _renderEngine->getResourceManager().textureLibrary().getStats().textures);
    }
}
