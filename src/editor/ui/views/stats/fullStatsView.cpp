#include <algorithm>
#include <cfloat>
#include <chrono>
#include <cmath>
#include <cstddef>
#include <cstdio>
#include <cstring>
#include <imgui.h>
#include <optional>
#include <vulkan/vulkan.hpp>
#include <vulkan/vulkan_to_string.hpp>

#include "assetsLibrary.h"
#include "frameTimeline.h"
#include "fullStatsView.h"
#include "meshManager.h"
#include "renderEngine.h"

using namespace vax;
using namespace vax::editor;

namespace {

float toMs(std::chrono::steady_clock::duration duration) noexcept {
    return std::chrono::duration<float, std::milli>(duration).count();
}

} // namespace

void FullStatsView::updateUI(const vax::time::FrameTime& frameTime) {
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
    if (ImGui::Begin("Full stats", &_isShown, flags)) {
        _showContents();
    }
    ImGui::End();
}

void FullStatsView::_showContents() {
    if (ImGui::BeginTabBar("FullStatsTabs")) {
        if (ImGui::BeginTabItem("Frame")) {
            _showFrameTab();
            ImGui::EndTabItem();
        }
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
        if (ImGui::BeginTabItem("Assets")) {
            _showAssetsTab();
            ImGui::EndTabItem();
        }
        ImGui::EndTabBar();
    }
}

void FullStatsView::_showFrameTab() {
    if (!_frameProfiler) {
        ImGui::TextDisabled("No frame profiler linked");
        return;
    }

    const auto& frameZoneLevels = _frameProfiler->getFrameZoneInfos();
    auto frameStart = _currentFrameStart;
    for (const auto& [name, zoneInfo] : frameZoneLevels.front()) {
        frameStart = std::max(frameStart, zoneInfo.start);
    }
    if (frameStart != _currentFrameStart) {
        _previousFrameStart = _currentFrameStart;
        _currentFrameStart = frameStart;
    }
    if (_previousFrameStart == std::chrono::steady_clock::time_point{}) {
        return;
    }

    _frameStatsDebouncer.execute([this, &frameZoneLevels]() {
        _frameZoneInfos.clear();
        for (const auto& levelZones : frameZoneLevels) {
            for (const auto& [name, zoneInfo] : levelZones) {
                auto& zone = _frameZoneInfos.emplace_back(zoneInfo);
                if (zone.start >= _currentFrameStart) {
                    zone.start = _previousFrameStart + (zone.start - _currentFrameStart);
                }
            }
        }
        std::stable_sort(_frameZoneInfos.begin(), _frameZoneInfos.end(), [](const auto& lhs, const auto& rhs) {
            return lhs.start != rhs.start ? lhs.start < rhs.start : lhs.depth < rhs.depth;
        });
    });

    const auto rootIt =
        std::find_if(_frameZoneInfos.begin(), _frameZoneInfos.end(), [](const auto& zone) { return zone.depth == 0; });
    if (rootIt == _frameZoneInfos.end() || rootIt->duration <= std::chrono::steady_clock::duration::zero()) {
        ImGui::TextDisabled("No frame data yet");
        return;
    }
    const auto& rootZone = *rootIt;
    const float frameMs = toMs(rootZone.duration);
    ImGui::Text("%s: %.3f ms, FPS: %.0f", rootZone.name.c_str(), frameMs, 1000.0f / frameMs);
    ImGui::Spacing();

    const float budgetMs = 1000.0f / MIN_EDITOR_FPS;
    FrameTimeline::Options timelineOptions;
    timelineOptions.budget =
        std::chrono::duration_cast<FrameTimeline::Duration>(std::chrono::duration<float, std::milli>(budgetMs));
    FrameTimeline::draw("##editorFrameTimeline", _frameZoneInfos, rootZone.duration, timelineOptions);
    ImGui::Spacing();

    constexpr ImGuiTableFlags tableFlags =
        ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH | ImGuiTableFlags_SizingStretchSame;
    if (ImGui::BeginTable("EditorFrameZones", 5, tableFlags)) {
        ImGui::TableSetupColumn("Zone", ImGuiTableColumnFlags_WidthStretch, 2.0f);
        ImGui::TableSetupColumn("ms", ImGuiTableColumnFlags_WidthStretch, 1.0f);
        ImGui::TableSetupColumn("% of budget", ImGuiTableColumnFlags_WidthStretch, 1.0f);
        ImGui::TableSetupColumn("Min ms", ImGuiTableColumnFlags_WidthStretch, 1.0f);
        ImGui::TableSetupColumn("Max ms", ImGuiTableColumnFlags_WidthStretch, 1.0f);
        ImGui::TableHeadersRow();

        for (std::size_t i = 0; i < _frameZoneInfos.size(); ++i) {
            const auto& zoneInfo = _frameZoneInfos[i];
            const float durationMs = toMs(zoneInfo.duration);
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::Text("%*s", zoneInfo.depth * 2, "");
            ImGui::SameLine(0.0f, 0.0f);
            ImGui::PushID(static_cast<int>(i));
            ImGui::ColorButton(
                "##zoneColor",
                ImGui::ColorConvertU32ToFloat4(FrameTimeline::zoneColor(i)),
                ImGuiColorEditFlags_NoTooltip,
                ImVec2(10.0f, 10.0f)
            );
            ImGui::PopID();
            ImGui::SameLine();
            ImGui::TextUnformatted(zoneInfo.name.c_str());
            ImGui::TableNextColumn();
            ImGui::Text("%.3f", durationMs);
            ImGui::TableNextColumn();
            ImGui::Text("%.1f", 100.0f * durationMs / budgetMs);
            ImGui::TableNextColumn();
            ImGui::Text("%.3f", toMs(zoneInfo.durationRange.min));
            ImGui::TableNextColumn();
            ImGui::Text("%.3f", toMs(zoneInfo.durationRange.max));
        }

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
        ImGui::EndTable();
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

void FullStatsView::_showAssetsTab() {
    if (!_renderEngine || !_assetsLibrary) {
        ImGui::TextDisabled("Assets library is not linked");
        return;
    }
    constexpr float bytesInMiB = 1024.0f * 1024.0f;

    const auto geometry = _renderEngine->getResourceManager().meshManager().getGeometryStats();
    ImGui::Text("Meshes in MeshManager: %u", geometry.meshes);

    auto showBufferUsage = [](const char* label,
                              size_t index,
                              const rhi::MeshManager::GeometryStats::GeometryBufferUsage& usage) {
        constexpr float toMiB = 1.0f / (1024.0f * 1024.0f);
        const float fraction = usage.maxElements > 0
                                   ? static_cast<float>(usage.usedElements) / static_cast<float>(usage.maxElements)
                                   : 0.0f;
        const float usedMiB = static_cast<float>(usage.usedElements) * usage.elementSize * toMiB;
        const float maxMiB = static_cast<float>(usage.maxElements) * usage.elementSize * toMiB;
        ImGui::Text(
            "%s #%zu: %u / %u (%.2f / %.2f MiB)", label, index, usage.usedElements, usage.maxElements, usedMiB, maxMiB
        );
        char overlay[32];
        std::snprintf(overlay, sizeof(overlay), "%.1f%%", fraction * 100.0f);
        ImGui::ProgressBar(fraction, ImVec2(-FLT_MIN, 0.0f), overlay);
        ImGui::TextDisabled(
            "chunks: %u used, %u free, largest free: %u", usage.usedChunks, usage.freeChunks, usage.largestFreeChunk
        );
    };
    for (size_t i = 0; i < geometry.vertexBuffers.size(); ++i) {
        showBufferUsage("Vertex buffer", i, geometry.vertexBuffers[i]);
    }
    for (size_t i = 0; i < geometry.indexBuffers.size(); ++i) {
        showBufferUsage("Index buffer", i, geometry.indexBuffers[i]);
    }
    ImGui::Separator();

    struct ModelRow final {
        uint32_t id = 0;
        const char* prefab = "-";
        const char* node = "-";
        const char* source = "-";
        uint32_t vertices = 0;
        uint32_t indices = 0;
        uint32_t submeshes = 0;
        long bytes = 0;
        std::optional<uint32_t> vertexOffset;
        std::optional<uint32_t> indexOffset;
    };

    std::vector<ModelRow> rows(_assetsLibrary->drawableModelCount());
    for (size_t i = 0; i < rows.size(); ++i) {
        const auto& model = _assetsLibrary->drawableModel(static_cast<ecs::DrawableModelId>(i));
        const auto& mesh = model.getMesh();
        auto& row = rows[i];
        row.id = static_cast<uint32_t>(i);
        row.vertices = mesh.vertexCount();
        row.indices = mesh.indexCount();
        row.submeshes = static_cast<uint32_t>(model.submeshCount());
        row.bytes = static_cast<long>(row.vertices) * static_cast<long>(sizeof(rhi::Vertex)) +
                    static_cast<long>(row.indices) * static_cast<long>(sizeof(uint32_t));
        if (!mesh.name().empty()) {
            row.source = mesh.name().c_str();
        }
        if (mesh.isBound()) {
            row.vertexOffset = mesh.globalMemoryVertexCursor().offset;
            row.indexOffset = mesh.globalMemoryIndexCursor().offset;
        }
    }
    for (const auto& [prefabId, prefab] : _assetsLibrary->getPrefabs()) {
        for (const auto& node : prefab.nodes) {
            if (node.model && *node.model < rows.size()) {
                rows[*node.model].prefab = prefabId.c_str();
                rows[*node.model].node = node.name.c_str();
            }
        }
    }

    uint64_t totalVertices = 0;
    uint64_t totalIndices = 0;
    long totalBytes = 0;
    for (const auto& row : rows) {
        totalVertices += row.vertices;
        totalIndices += row.indices;
        totalBytes += row.bytes;
    }

    constexpr ImGuiTableFlags tableFlags = ImGuiTableFlags_Borders | ImGuiTableFlags_RowBg | ImGuiTableFlags_Resizable |
                                           ImGuiTableFlags_ScrollY | ImGuiTableFlags_SizingFixedFit |
                                           ImGuiTableFlags_Sortable;
    const float tableHeight = -ImGui::GetFrameHeightWithSpacing();
    if (ImGui::BeginTable("ModelsTable", 11, tableFlags, ImVec2(0.0f, tableHeight))) {
        ImGui::TableSetupScrollFreeze(0, 1);
        ImGui::TableSetupColumn("Id", ImGuiTableColumnFlags_DefaultSort);
        ImGui::TableSetupColumn("Prefab");
        ImGui::TableSetupColumn("Node");
        ImGui::TableSetupColumn("Vertices");
        ImGui::TableSetupColumn("Indices");
        ImGui::TableSetupColumn("Triangles");
        ImGui::TableSetupColumn("Submeshes");
        ImGui::TableSetupColumn("Size, MiB");
        ImGui::TableSetupColumn("VB offset");
        ImGui::TableSetupColumn("IB offset");
        ImGui::TableSetupColumn("Source", ImGuiTableColumnFlags_WidthStretch | ImGuiTableColumnFlags_NoSort);
        ImGui::TableHeadersRow();

        if (const ImGuiTableSortSpecs* sortSpecs = ImGui::TableGetSortSpecs(); sortSpecs && sortSpecs->SpecsCount > 0) {
            const auto& spec = sortSpecs->Specs[0];
            const bool ascending = spec.SortDirection == ImGuiSortDirection_Ascending;
            auto key = [&spec](const ModelRow& row) -> int64_t {
                switch (spec.ColumnIndex) {
                case 3:
                    return row.vertices;
                case 4:
                case 5:
                    return row.indices;
                case 6:
                    return row.submeshes;
                case 7:
                    return row.bytes;
                case 8:
                    return row.vertexOffset.value_or(0);
                case 9:
                    return row.indexOffset.value_or(0);
                default:
                    return row.id;
                }
            };
            std::stable_sort(rows.begin(), rows.end(), [&](const ModelRow& a, const ModelRow& b) {
                if (spec.ColumnIndex == 1 || spec.ColumnIndex == 2) {
                    const int cmp =
                        spec.ColumnIndex == 1 ? std::strcmp(a.prefab, b.prefab) : std::strcmp(a.node, b.node);
                    return ascending ? cmp < 0 : cmp > 0;
                }
                return ascending ? key(a) < key(b) : key(a) > key(b);
            });
        }

        for (const auto& row : rows) {
            ImGui::TableNextRow();
            ImGui::TableNextColumn();
            ImGui::Text("%u", row.id);
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(row.prefab);
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(row.node);
            ImGui::TableNextColumn();
            ImGui::Text("%u", row.vertices);
            ImGui::TableNextColumn();
            ImGui::Text("%u", row.indices);
            ImGui::TableNextColumn();
            ImGui::Text("%u", row.indices / 3);
            ImGui::TableNextColumn();
            ImGui::Text("%u", row.submeshes);
            ImGui::TableNextColumn();
            ImGui::Text("%.3f", static_cast<float>(row.bytes) / bytesInMiB);
            ImGui::TableNextColumn();
            if (row.vertexOffset) {
                ImGui::Text("%u", *row.vertexOffset);
            } else {
                ImGui::TextDisabled("-");
            }
            ImGui::TableNextColumn();
            if (row.indexOffset) {
                ImGui::Text("%u", *row.indexOffset);
            } else {
                ImGui::TextDisabled("-");
            }
            ImGui::TableNextColumn();
            ImGui::TextUnformatted(row.source);
        }
        ImGui::EndTable();
    }
    ImGui::Text(
        "Models: %zu, vertices: %llu, triangles: %llu, geometry: %.3f MiB",
        rows.size(),
        static_cast<unsigned long long>(totalVertices),
        static_cast<unsigned long long>(totalIndices / 3),
        static_cast<float>(totalBytes) / bytesInMiB
    );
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
