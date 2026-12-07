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
    // for (const auto& entity : sceneSnapshot.getWorldSnapshot().getEntities()) {
    //     std::cout << entity.worldTransform.modelMatrix[0][0] << " " << entity.worldTransform.modelMatrix[0][1] << " " << entity.worldTransform.modelMatrix[0][2] << " " << entity.worldTransform.modelMatrix[0][3] << std::endl;
    //     std::cout << entity.worldTransform.modelMatrix[1][0] << " " << entity.worldTransform.modelMatrix[1][1] << " " << entity.worldTransform.modelMatrix[1][2] << " " << entity.worldTransform.modelMatrix[1][3] << std::endl;
    //     std::cout << entity.worldTransform.modelMatrix[2][0] << " " << entity.worldTransform.modelMatrix[2][1] << " " << entity.worldTransform.modelMatrix[2][2] << " " << entity.worldTransform.modelMatrix[2][3] << std::endl;
    //     std::cout << entity.worldTransform.modelMatrix[3][0] << " " << entity.worldTransform.modelMatrix[3][1] << " " << entity.worldTransform.modelMatrix[3][2] << " " << entity.worldTransform.modelMatrix[3][3] << std::endl;
    // }
    _editorScene.get()->setSimulationSceneSnapshot(&sceneSnapshot);
    _editorRenderer.get().update(_editorScene.get());
    auto renderResult = _editorRenderer.get().render(_editorScene.get());
    if (!renderResult) [[unlikely]] {
        _logger.error("Failed to render frame!");
    }
}

void EditorController::load(const std::string& scenePath, std::function<void(bool)> onLoaded) noexcept {
    _sceneLoader = std::make_unique<scene::SceneLoader>(
        _vkEngine.get(),
        _pipelineManager.get(),
        _resourceManager.get(),
        _mainThreadRunner.get(),
        _framesInFlight,
        _drawableInstances
    );
    _sceneLoader->asyncLoadScene(
        scenePath, [this, onLoaded = std::move(onLoaded)](std::optional<scene::SceneLoader::LoadingResult> result) {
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
