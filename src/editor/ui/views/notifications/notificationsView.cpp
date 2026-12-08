#include "notificationsView.h"
#include "IconsFontAwesome6.h"
#undef Status
#include "imgui.h"
#include <algorithm>
#include <cfloat>
#include <string>

using namespace vax::editor;

const char* _icon(NotificationsView::Type type) {
    switch (type) {
    case NotificationsView::Type::Info:
        return ICON_FA_CIRCLE_INFO;
    case NotificationsView::Type::Success:
        return ICON_FA_CIRCLE_CHECK;
    case NotificationsView::Type::Warning:
        return ICON_FA_TRIANGLE_EXCLAMATION;
    case NotificationsView::Type::Error:
        return ICON_FA_CIRCLE_EXCLAMATION;
    }
    return ICON_FA_CIRCLE_INFO;
}

ImVec4 _color(NotificationsView::Type type) {
    switch (type) {
    case NotificationsView::Type::Info:
        return ImVec4(0.45f, 0.75f, 1.0f, 1.0f);
    case NotificationsView::Type::Success:
        return ImVec4(0.4f, 0.85f, 0.45f, 1.0f);
    case NotificationsView::Type::Warning:
        return ImVec4(1.0f, 0.8f, 0.3f, 1.0f);
    case NotificationsView::Type::Error:
        return ImVec4(1.0f, 0.4f, 0.4f, 1.0f);
    }
    return ImVec4(1.0f, 1.0f, 1.0f, 1.0f);
}

void NotificationsView::push(Type type, std::string message) {
    push(type, std::move(message), type == Type::Error ? ERROR_DURATION : DEFAULT_DURATION);
}

void NotificationsView::push(Type type, std::string message, std::chrono::milliseconds duration) {
    std::lock_guard lock(_pendingMutex);
    _pending.push_back({
        .id = 0,
        .type = type,
        .message = std::move(message),
        .duration = duration,
    });
}

void NotificationsView::_takePending() {
    std::vector<Notification> pending;
    {
        std::lock_guard lock(_pendingMutex);
        pending.swap(_pending);
    }
    for (auto& notification : pending) {
        notification.id = _nextId++;
        _notifications.push_back(std::move(notification));
    }
    while (_notifications.size() > MAX_VISIBLE) {
        _notifications.pop_front();
    }
}

void NotificationsView::updateUI(const vax::time::FrameTime&) {
    const Clock::time_point now = Clock::now();
    const Clock::duration delta = now - _lastUpdate;
    _lastUpdate = now;

    _takePending();
    if (_notifications.empty()) {
        return;
    }

    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    float bottomY = viewport->WorkPos.y + viewport->WorkSize.y - PADDING;

    for (auto it = _notifications.rbegin(); it != _notifications.rend();) {
        Notification& notification = *it;
        const bool isInfinite = notification.duration == Clock::duration::zero();

        float alpha = 1.0f;
        if (!isInfinite) {
            const Clock::duration left = notification.duration - notification.elapsed;
            if (left <= Clock::duration::zero()) {
                it = decltype(it)(_notifications.erase(std::next(it).base()));
                continue;
            }
            if (left < FADE_DURATION) {
                alpha = std::chrono::duration<float>(left) / std::chrono::duration<float>(FADE_DURATION);
            }
        }

        const bool isHovered = !_drawNotification(notification, bottomY, alpha);
        if (notification.duration == Clock::duration::max()) {
            it = decltype(it)(_notifications.erase(std::next(it).base()));
            continue;
        }
        if (!isInfinite && !isHovered) {
            notification.elapsed += delta;
        }
        ++it;
    }
}

bool NotificationsView::_drawNotification(Notification& notification, float& bottomY, float alpha) {
    const ImGuiViewport* viewport = ImGui::GetMainViewport();
    const float rightX = viewport->WorkPos.x + viewport->WorkSize.x - PADDING;

    ImGui::SetNextWindowViewport(viewport->ID);
    ImGui::SetNextWindowPos(ImVec2(rightX, bottomY), ImGuiCond_Always, ImVec2(1.0f, 1.0f));
    ImGui::SetNextWindowSizeConstraints(ImVec2(WIDTH, 0.0f), ImVec2(WIDTH, FLT_MAX));
    ImGui::SetNextWindowBgAlpha(0.92f * alpha);

    constexpr ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
                                       ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoFocusOnAppearing |
                                       ImGuiWindowFlags_NoNav | ImGuiWindowFlags_NoDocking | ImGuiWindowFlags_NoMove;

    const std::string windowName = "##notification" + std::to_string(notification.id);
    const ImVec4 color = _color(notification.type);

    ImGui::PushStyleVar(ImGuiStyleVar_Alpha, alpha);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 6.0f);
    ImGui::PushStyleColor(ImGuiCol_Border, color);

    bool isHovered = false;
    if (ImGui::Begin(windowName.c_str(), nullptr, flags)) {
        ImGui::TextColored(color, "%s", _icon(notification.type));
        ImGui::SameLine();

        const float closeButtonWidth = ImGui::GetFrameHeight();
        ImGui::PushTextWrapPos(ImGui::GetContentRegionMax().x - closeButtonWidth - ImGui::GetStyle().ItemSpacing.x);
        ImGui::TextUnformatted(notification.message.c_str());
        ImGui::PopTextWrapPos();

        ImGui::SameLine(ImGui::GetContentRegionMax().x - closeButtonWidth);
        ImGui::PushStyleColor(ImGuiCol_Button, ImVec4(0, 0, 0, 0));
        if (ImGui::Button(ICON_FA_XMARK, ImVec2(closeButtonWidth, 0.0f))) {
            notification.duration = Clock::duration::max();
        }
        ImGui::PopStyleColor();

        isHovered = ImGui::IsWindowHovered(ImGuiHoveredFlags_ChildWindows);
        bottomY -= ImGui::GetWindowHeight() + SPACING;
    }
    ImGui::End();

    ImGui::PopStyleColor();
    ImGui::PopStyleVar(2);
    return !isHovered;
}
