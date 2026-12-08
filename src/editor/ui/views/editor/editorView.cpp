#include "editorView.h"

using namespace vax;
using namespace vax::editor;

void EditorView::updateUI(const vax::time::FrameTime& frameTime) {
    _frameProfiler->beginFrameZone("frame", 0);
    _frameProfiler->beginFrameZone("update_ui", 1);
    std::this_thread::sleep_for(std::chrono::milliseconds(3));
    if (_shouldClose) {
        _shouldClose = false;
        MenuView::_onClose();
        return;
    }
    MenuView::updateUI(frameTime);
    if (_simulationView) {
        _simulationView->updateUI(frameTime);
    }
    _loadingView->updateUI(frameTime);
    _frameProfiler->endFrameZone("update_ui");
}

void EditorView::viewWillShow() {
    MenuView::viewWillShow();
    _isLoading = true;
    _loadingView->setMessage("Loading project");
    _loadingView->setProgress(std::nullopt);
    _loadingView->setShown(true);
    _editorController->load(_projectPath, [this](bool success) {
        _isLoading = false;
        _loadingView->setShown(false);
        if (_isCancelling) {
            _isCancelling = false;
            _shouldClose = true;
            return;
        }
        _isLoaded = success;
        if (!success) {
            _logger.error("Failed to load project: ", _projectPath);
        }
        _statsView->linkAssetsLibrary(_editorController->getAssetsLibrary());
        _simulationView = std::make_unique<SimulationView>(
            _editorRenderer.get(), _editorRenderer_new, *_editorController->getSimulationEngine()
        );
        _menuItems.push_back({"Simulation", true, [this]() {
                                  _simulationView->setShown(!_simulationView->isShown());
                              }});
    });
}

void EditorView::_onClose() {
    if (_isLoading) {
        _cancelLoadingAndClose();
        return;
    }
    MenuView::_onClose();
}

void EditorView::_cancelLoadingAndClose() {
    if (!_isLoading || _isCancelling) {
        return;
    }
    _isCancelling = true;
    _loadingView->setMessage("Cancelling");
    _editorController->cancelLoading();
}

bool EditorView::draw(const vax::time::FrameTime& frameTime) {
    if (_isLoading) {
        _loadingView->draw(frameTime);
        return true;
    }
    std::this_thread::sleep_for(std::chrono::milliseconds(3));

    _editorController->draw(frameTime);

    _frameProfiler->endFrameZone("frame");
    return true;
}