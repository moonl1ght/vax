#pragma once

#include "frameTime.h"
#include <chrono>
#include <cstdint>
#include <deque>
#include <mutex>
#include <string>
#include <vector>

namespace vax::editor {

class NotificationsView final {
  public:
    enum class Type { Info, Success, Warning, Error };

    using Clock = std::chrono::steady_clock;

    NotificationsView() = default;
    ~NotificationsView() = default;

    NotificationsView(const NotificationsView& other) = delete;
    NotificationsView& operator=(const NotificationsView& other) = delete;
    NotificationsView(NotificationsView&& other) noexcept = delete;
    NotificationsView& operator=(NotificationsView&& other) noexcept = delete;

    void push(Type type, std::string message);

    void push(Type type, std::string message, std::chrono::milliseconds duration);

    void info(std::string message) { push(Type::Info, std::move(message)); }
    void success(std::string message) { push(Type::Success, std::move(message)); }
    void warning(std::string message) { push(Type::Warning, std::move(message)); }
    void error(std::string message) { push(Type::Error, std::move(message)); }

    void updateUI(const vax::time::FrameTime& frameTime);

  private:
    struct Notification final {
        uint64_t id;
        Type type;
        std::string message;
        Clock::duration duration;
        Clock::duration elapsed = Clock::duration::zero();
    };

    static constexpr float WIDTH = 600.0f;
    static constexpr float PADDING = 16.0f;
    static constexpr float SPACING = 8.0f;
    static constexpr size_t MAX_VISIBLE = 5;
    static constexpr std::chrono::milliseconds FADE_DURATION{300};
    static constexpr std::chrono::milliseconds DEFAULT_DURATION{4000};
    static constexpr std::chrono::milliseconds ERROR_DURATION{8000};

    std::mutex _pendingMutex;
    std::vector<Notification> _pending;

    std::deque<Notification> _notifications;
    uint64_t _nextId = 0;
    Clock::time_point _lastUpdate = Clock::now();

    void _takePending();

    bool _drawNotification(Notification& notification, float& bottomY, float alpha);
};

} // namespace vax::editor
