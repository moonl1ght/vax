#include "frameTimeline.h"
#include <algorithm>
#include <array>
#include <cstdio>

using namespace vax;
using namespace vax::editor;

namespace {

float toMs(FrameTimeline::Duration duration) noexcept {
    return std::chrono::duration<float, std::milli>(duration).count();
}

} // namespace

ImU32 FrameTimeline::zoneColor(std::size_t zoneIndex) noexcept {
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

void FrameTimeline::draw(
    const char* id,
    const std::vector<dev::FrameProfiler::FrameZoneInfo>& zones,
    Duration frameDuration,
    const Options& options
) {
    const float frameMs = toMs(frameDuration);
    if (frameMs <= 0.0f) {
        return;
    }
    const bool hasBudget = options.budget.has_value() && *options.budget > Duration::zero();
    const float budgetMs = hasBudget ? toMs(*options.budget) : frameMs;
    const float scaleMs = std::max(frameMs, budgetMs);
    const char* percentOf = hasBudget ? "budget" : "frame";

    constexpr float barRounding = 6.0f;
    constexpr float zoneRounding = 4.0f;
    constexpr float zoneGap = 1.0f;
    constexpr float depthInset = 2.0f;
    constexpr float minZoneHeight = 8.0f;
    constexpr ImU32 backgroundColor = IM_COL32(45, 45, 48, 255);
    constexpr ImU32 textColor = IM_COL32(20, 20, 20, 255);
    constexpr ImU32 freeColor = IM_COL32(106, 190, 115, 70);
    constexpr ImU32 freeTextColor = IM_COL32(200, 230, 200, 255);
    constexpr ImU32 overBudgetColor = IM_COL32(230, 60, 60, 70);
    constexpr ImU32 overBudgetBorderColor = IM_COL32(230, 60, 60, 255);

    const float height = options.height;
    const ImVec2 origin = ImGui::GetCursorScreenPos();
    const float width = std::max(ImGui::GetContentRegionAvail().x, 1.0f);
    const ImVec2 barMax(origin.x + width, origin.y + height);
    ImGui::InvisibleButton(id, ImVec2(width, height));

    ImDrawList* drawList = ImGui::GetWindowDrawList();
    drawList->AddRectFilled(origin, barMax, backgroundColor, barRounding);

    const auto toX = [&](float ms) { return origin.x + width * std::clamp(ms / scaleMs, 0.0f, 1.0f); };

    const auto frameStart = zones.empty()
                                ? std::chrono::steady_clock::time_point{}
                                : std::min_element(zones.begin(), zones.end(), [](const auto& lhs, const auto& rhs) {
                                      return lhs.start < rhs.start;
                                  })->start;

    const int minDepth =
        zones.empty() ? 0 : std::min_element(zones.begin(), zones.end(), [](const auto& lhs, const auto& rhs) {
                                return lhs.depth < rhs.depth;
                            })->depth;
    const float maxInset = std::max((height - minZoneHeight) * 0.5f, 0.0f);

    bool isZoneHovered = false;
    for (std::size_t i = 0; i < zones.size(); ++i) {
        const auto& zone = zones[i];
        const float startMs = toMs(zone.start - frameStart);
        const float durationMs = toMs(zone.duration);
        const float x0 = toX(startMs);
        const float x1 = std::max(toX(startMs + durationMs), x0 + 1.0f);
        const float inset = std::min(depthInset * static_cast<float>(zone.depth - minDepth), maxInset);
        const ImVec2 zoneMin(x0, origin.y + inset);
        const ImVec2 zoneMax(std::max(x1 - zoneGap, x0 + 1.0f), barMax.y - inset);
        drawList->AddRectFilled(zoneMin, zoneMax, zoneColor(i), zoneRounding);

        const char* name = zone.name.c_str();
        const ImVec2 textSize = ImGui::CalcTextSize(name);
        if (textSize.x + 6.0f <= x1 - x0) {
            drawList->AddText(ImVec2(x0 + 3.0f, origin.y + (height - textSize.y) * 0.5f), textColor, name);
        }

        if (ImGui::IsMouseHoveringRect(zoneMin, zoneMax)) {
            isZoneHovered = true;
            ImGui::SetTooltip(
                "%s\n%.3f ms (%.1f%% of %s)\nstarts at %.3f ms",
                name,
                durationMs,
                100.0f * durationMs / budgetMs,
                percentOf,
                startMs
            );
        }
    }

    char label[48];
    if (hasBudget && frameMs <= budgetMs) {
        const float freeMs = budgetMs - frameMs;
        const ImVec2 freeMin(toX(frameMs), origin.y);
        drawList->AddRectFilled(freeMin, barMax, freeColor, zoneRounding);
        std::snprintf(label, sizeof(label), "free %.2f ms", freeMs);
        const ImVec2 textSize = ImGui::CalcTextSize(label);
        if (textSize.x + 6.0f <= barMax.x - freeMin.x) {
            drawList->AddText(
                ImVec2(freeMin.x + (barMax.x - freeMin.x - textSize.x) * 0.5f, origin.y + (height - textSize.y) * 0.5f),
                freeTextColor,
                label
            );
        }
        if (!isZoneHovered && ImGui::IsMouseHoveringRect(freeMin, barMax)) {
            ImGui::SetTooltip("Free\n%.3f ms (%.1f%% of budget)", freeMs, 100.0f * freeMs / budgetMs);
        }
    } else if (hasBudget) {
        const float overMs = frameMs - budgetMs;
        const float budgetX = toX(budgetMs);
        const ImVec2 overMin(budgetX, origin.y);
        drawList->AddRectFilled(overMin, barMax, overBudgetColor, barRounding, ImDrawFlags_RoundCornersRight);
        drawList->AddLine(ImVec2(budgetX, origin.y - 2.0f), ImVec2(budgetX, barMax.y + 2.0f), IM_COL32_WHITE, 2.0f);
        drawList->AddRect(origin, barMax, overBudgetBorderColor, barRounding, 0, 2.0f);
        if (!isZoneHovered && ImGui::IsMouseHoveringRect(overMin, barMax)) {
            ImGui::SetTooltip("Over budget\n%.3f ms (%.1f%% of budget)", overMs, 100.0f * overMs / budgetMs);
        }
    }

    std::snprintf(label, sizeof(label), hasBudget ? "budget %.2f ms" : "%.2f ms", budgetMs);
    ImGui::SetCursorPosX(std::max(ImGui::GetContentRegionMax().x - ImGui::CalcTextSize(label).x, 0.0f));
    ImGui::TextDisabled("%s", label);
}
