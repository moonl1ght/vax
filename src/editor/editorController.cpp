#include "editorController.h"
#include "simulationConfig.h"

using namespace vax;
using namespace vax::editor;

void EditorController::_cleanup() noexcept {
    if (_inputController) {
        _inputController->removeObserver(this);
    }
    _resourceManager.get().cleanupEditorSceneResources();
    _editorRenderer.get().getIndirectDrawController().cleanup();
}

void EditorController::onMouseMove(const app::MouseMoveValue& value) {
    scene::EditorCameraUpdateContext editorCameraUpdateContext{
        .action = scene::EditorCameraUpdateContext::Action::ROTATE,
        .rotateBy = value.delta,
    };
    _editorScene.get()->updateMainCamera(editorCameraUpdateContext);
}

void EditorController::onMouseWheel(float delta) {
    scene::EditorCameraUpdateContext editorCameraUpdateContext{
        .action = scene::EditorCameraUpdateContext::Action::ZOOM,
        .zoomBy = 0.05f * delta,
    };
    _editorScene.get()->updateMainCamera(editorCameraUpdateContext);
}

void EditorController::onKeyEvent(const app::KeyEvent& keyEvent) {}

void EditorController::draw(const time::FrameTime& frameTime) noexcept {
    auto& sceneSnapshot = _simulationEngine->acquireSceneSnapshot();
    _editorScene.get()->setSimulationSceneSnapshot(&sceneSnapshot);
    _editorRenderer.get().update(_editorScene.get());
    auto renderResult = _editorRenderer.get().render(_editorScene.get());
    if (!renderResult) [[unlikely]] {
        _logger.error("Failed to render frame!");
    }
}

void EditorController::load(const std::string& projectPath, std::function<void(bool)> onLoaded) noexcept {
    _projectLoader = std::make_unique<project::ProjectLoader>();
    auto project = _projectLoader->openProject(projectPath);
    if (!project) {
        _logger.error("Failed to load project: ", projectPath);
        onLoaded(false);
        return;
    }
    _sceneLoader = std::make_unique<scene::SceneLoader>(
        _vkEngine.get(),
        _pipelineManager.get(),
        _resourceManager.get(),
        _mainThreadRunner.get(),
        _framesInFlight,
        _drawableInstances
    );
    _sceneLoader->asyncLoadScene(
        project->sceneConfig,
        [this, onLoaded = std::move(onLoaded)](std::optional<scene::SceneLoader::LoadingResult> result) {
            _sceneLoader.reset();
            if (!result) {
                _logger.error("Failed to load scene");
                onLoaded(false);
                return;
            }
            _assetsLibrary = result->assetsLibrary;
            _editorScene = std::move(result->editorScene);
            _editorScene.get()->resize(
                math::SizeUI(_windowController.get().getWindow(0)->vkWindow()->swapchain()->swapchainExtent)
            );
            _editorRenderer.get().load(result->assetsLibrary, _maxCommands, _maxInstances);

            _simulationEngine = std::make_unique<sim::SimulationEngine>();
            auto simultationSetupResult = _simulationEngine->setup(
                sim::SimulationConfig::defaultConfig(), result->assetsLibrary, std::move(result->simulationScene)
            );
            if (!simultationSetupResult) {
                _logger.error("Failed to setup simulation engine");
                onLoaded(false);
                return;
            }
            onLoaded(true);
        }
    );
}

void EditorController::cancelLoading() noexcept {
    if (_sceneLoader) {
        _sceneLoader->cancel();
    }
}
