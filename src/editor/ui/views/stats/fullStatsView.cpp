#include <algorithm>
#include <imgui.h>
#include <vulkan/vulkan.hpp>
#include <vulkan/vulkan_to_string.hpp>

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
        if (ImGui::BeginTabItem("Textures")) {
            _showTexturesTab();
            ImGui::EndTabItem();
        }
        if (ImGui::BeginTabItem("Buffers")) {
            _showBuffersTab();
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
        auto& resourceManager = _renderEngine->getResourceManager();
        const auto textureStats = resourceManager.textureLibrary().getStats();
        const auto bufferOwnerStats = _collectBufferStats();

        uint32_t buffersCount = 0;
        long buffersBytes = 0;
        std::vector<long> ownerBytes;
        ownerBytes.reserve(bufferOwnerStats.size());
        for (const auto& ownerStats : bufferOwnerStats) {
            long bytes = 0;
            for (const auto& bufferInfo : ownerStats.stats.bufferInfos) {
                bytes += bufferInfo.sizeInBytes;
            }
            ownerBytes.push_back(bytes);
            buffersBytes += bytes;
            buffersCount += ownerStats.stats.buffers;
        }
        long texturesBytes = 0;
        for (const auto& textureInfo : textureStats.textureInfos) {
            texturesBytes += textureInfo.sizeInBytes;
        }

        ImGui::Text("Textures: %u", textureStats.textures);
        ImGui::SameLine(0.0f, 24.0f);
        ImGui::Text("Buffers: %u", buffersCount);

        _gpuStatsDebouncer.execute([this]() { _gpuStats = _systemInfo.getGPUStats(); });
        const auto& gpuMemory = _gpuStats.memoryStats;
        const float gpuTotalMiB = static_cast<float>(gpuMemory.total);
        auto percentOfGpu = [gpuTotalMiB](float mib) { return gpuTotalMiB > 0.0f ? mib / gpuTotalMiB * 100.0f : 0.0f; };

        constexpr float bytesInMiB = 1024.0f * 1024.0f;
        const float texturesMiB = texturesBytes / bytesInMiB;
        const float buffersMiB = buffersBytes / bytesInMiB;
        const float ownMiB = texturesMiB + buffersMiB;

        ImGui::Separator();
        ImGui::Text("GPU memory: %s, %d MiB total", _gpuStats.name.c_str(), gpuMemory.total);
        ImGui::Text("Used on GPU: %d MiB (%.1f%%)", gpuMemory.used, percentOfGpu(static_cast<float>(gpuMemory.used)));
        ImGui::Indent();
        ImGui::Text("Tracked resources: %.3f MiB (%.2f%%)", ownMiB, percentOfGpu(ownMiB));
        ImGui::Indent();
        ImGui::Text("Textures: %.3f MiB (%.2f%%)", texturesMiB, percentOfGpu(texturesMiB));
        ImGui::Text("Buffers: %.3f MiB (%.2f%%)", buffersMiB, percentOfGpu(buffersMiB));
        ImGui::Indent();
        for (size_t i = 0; i < bufferOwnerStats.size(); ++i) {
            const float ownerMiB = ownerBytes[i] / bytesInMiB;
            ImGui::Text(
                "%s: %.3f MiB (%.2f%%), %u buffers",
                bufferOwnerStats[i].owner,
                ownerMiB,
                percentOfGpu(ownerMiB),
                bufferOwnerStats[i].stats.buffers
            );
        }
        ImGui::Unindent();
        ImGui::Unindent();
        const float otherMiB = std::max(0.0f, static_cast<float>(gpuMemory.used) - ownMiB);
        ImGui::Text("Other (untracked, other processes): %.0f MiB (%.1f%%)", otherMiB, percentOfGpu(otherMiB));
        ImGui::Unindent();
    }
}

void FullStatsView::_showTexturesTab() {
    if (_renderEngine) {
        const auto& textureLibrary = _renderEngine->getResourceManager().textureLibrary();
        auto stats = textureLibrary.getStats();
        float totalSizeInMiB = 0.0f;
        ImGui::Text("Textures: %u", stats.textures);

        constexpr ImGuiTableFlags tableFlags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg |
                                               ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollY |
                                               ImGuiTableFlags_SizingFixedFit;
        const float tableHeight = -ImGui::GetFrameHeightWithSpacing();
        if (ImGui::BeginTable("TexturesTable", 5, tableFlags, ImVec2(0.0f, tableHeight))) {
            ImGui::TableSetupScrollFreeze(0, 1);
            ImGui::TableSetupColumn("Name");
            ImGui::TableSetupColumn("Format");
            ImGui::TableSetupColumn("Resolution");
            ImGui::TableSetupColumn("Size, MiB");
            ImGui::TableSetupColumn("Id", ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableHeadersRow();

            for (const auto& textureInfo : stats.textureInfos) {
                float sizeInMiB = textureInfo.sizeInBytes / 1024.0f / 1024.0f;
                totalSizeInMiB += sizeInMiB;

                ImGui::TableNextRow();
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(textureInfo.name.c_str());
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(vk::to_string(static_cast<vk::Format>(textureInfo.format)).c_str());
                ImGui::TableNextColumn();
                ImGui::Text("%ux%u", textureInfo.size.width, textureInfo.size.height);
                ImGui::TableNextColumn();
                ImGui::Text("%.3f", sizeInMiB);
                ImGui::TableNextColumn();
                ImGui::TextUnformatted(textureInfo.id.c_str());
            }
            ImGui::EndTable();
        }
        ImGui::Text("Total size: %.3f MiB", totalSizeInMiB);
    }
}

void FullStatsView::_showBuffersTab() {
    if (_renderEngine) {
        const auto bufferOwnerStats = _collectBufferStats();
        uint32_t buffersCount = 0;
        for (const auto& ownerStats : bufferOwnerStats) {
            buffersCount += ownerStats.stats.buffers;
        }
        float totalSizeInMiB = 0.0f;
        ImGui::Text("Buffers: %u", buffersCount);

        constexpr ImGuiTableFlags tableFlags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg |
                                               ImGuiTableFlags_Resizable | ImGuiTableFlags_ScrollY |
                                               ImGuiTableFlags_SizingFixedFit;
        const float tableHeight = -ImGui::GetFrameHeightWithSpacing();
        if (ImGui::BeginTable("BuffersTable", 5, tableFlags, ImVec2(0.0f, tableHeight))) {
            ImGui::TableSetupScrollFreeze(0, 1);
            ImGui::TableSetupColumn("Owner");
            ImGui::TableSetupColumn("Name", ImGuiTableColumnFlags_WidthStretch);
            ImGui::TableSetupColumn("Size, MiB");
            ImGui::TableSetupColumn("Kind");
            ImGui::TableSetupColumn("Registry");
            ImGui::TableHeadersRow();

            for (const auto& ownerStats : bufferOwnerStats) {
                for (const auto& bufferInfo : ownerStats.stats.bufferInfos) {
                    float sizeInMiB = bufferInfo.sizeInBytes / 1024.0f / 1024.0f;
                    totalSizeInMiB += sizeInMiB;

                    ImGui::TableNextRow();
                    ImGui::TableNextColumn();
                    ImGui::TextUnformatted(ownerStats.owner);
                    ImGui::TableNextColumn();
                    ImGui::TextUnformatted(bufferInfo.name.c_str());
                    ImGui::TableNextColumn();
                    ImGui::Text("%.3f", sizeInMiB);
                    ImGui::TableNextColumn();
                    ImGui::TextUnformatted(_bufferKindName(bufferInfo.kind));
                    ImGui::TableNextColumn();
                    if (bufferInfo.registryIndex) {
                        ImGui::Text("#%u", *bufferInfo.registryIndex);
                    } else {
                        ImGui::TextDisabled("-");
                    }
                }
            }
            ImGui::EndTable();
        }
        ImGui::Text("Total size: %.3f MiB", totalSizeInMiB);
    }
}

std::vector<FullStatsView::BufferOwnerStats> FullStatsView::_collectBufferStats() {
    auto& resourceManager = _renderEngine->getResourceManager();
    return {
        {"BufferManager", resourceManager.getBufferManager().getStats()},
        {"IndirectDraw", _renderEngine->getEditorRenderer().getIndirectDrawController().getStats()},
        {"EnvironmentMap", resourceManager.environmentMap().getStats()},
        {"MeshManager", resourceManager.meshManager().getStats()},
        {"MaterialManager", resourceManager.materialManager().getStats()},
        {"SSBOManager", resourceManager.ssboManager().getStats()},
    };
}

const char* FullStatsView::_bufferKindName(rhi::BufferStats::Kind kind) noexcept {
    switch (kind) {
    case rhi::BufferStats::Kind::Structured:
        return "Structured";
    case rhi::BufferStats::Kind::Constant:
        return "Constant";
    case rhi::BufferStats::Kind::Unregistered:
        return "Unregistered";
    }
    return "Unknown";
}
