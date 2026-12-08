#pragma once

#include "frameTime.h"
#include "logger.h"
#include "notificationsView.h"
#include "uiEngine.h"
#include "viewBuilder.h"
#include "viewNode.h"

namespace vax::editor {
class ViewManager final {
  public:
    ViewManager(UIEngine& uiEngine, ViewBuilder& viewBuilder)
        : _uiEngine(uiEngine)
        , _viewBuilder(viewBuilder) {}

    ~ViewManager() = default;

    ViewManager(const ViewManager& other) = delete;
    ViewManager& operator=(const ViewManager& other) = delete;
    ViewManager(ViewManager&& other) noexcept = delete;
    ViewManager& operator=(ViewManager&& other) noexcept = delete;

    bool update(const vax::time::FrameTime& frameTime);

    void setRootView(std::unique_ptr<View> view);

    void pushView(std::unique_ptr<View> view);

    void popView();

    ViewBuilder& viewBuilder() { return _viewBuilder.get(); }

    NotificationsView& notifications() noexcept { return _notificationsView; }

  private:
    dev::Logger _logger = dev::Logger("ViewManager");

    std::reference_wrapper<UIEngine> _uiEngine;
    std::reference_wrapper<ViewBuilder> _viewBuilder;

    NotificationsView _notificationsView;

    std::unique_ptr<ViewNode> _rootNode = nullptr;

    ViewNode* _topViewNode = nullptr;

    std::unique_ptr<ViewNode> _pendingRootViewNode = nullptr;
    std::unique_ptr<ViewNode> _pendingPushViewNode = nullptr;
    bool _isPendingPop = false;

    bool _isUpdating = false;

    void _swapRootViewNode(std::unique_ptr<ViewNode> viewNode);

    void _pushPendingViewNode(std::unique_ptr<ViewNode> viewNode);
};
} // namespace vax::editor