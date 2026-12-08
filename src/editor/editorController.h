#pragma once

#include "editorRenderer.h"
#include "editorScene.h"
#include "inputController.h"
#include "projectLoader.h"
#include "sceneLoader.h"
#include "simulationEngine.h"
#include "threadRunner.h"
#include <functional>
#include <string>

namespace vax::editor {
class EditorController final : public app::InputController::Observer {
  public:
    EditorController(
        editor::WindowController& windowController,
        rhi::VulkanEngine& vkEngine,
        rhi::PipelineManager& pipelineManager,
        rhi::ResourceManager& resourceManager,
        core::ThreadRunner& mainThreadRunner,
        gfx::EditorRenderer& editorRenderer
    ) noexcept
        : _windowController(windowController)
        , _vkEngine(vkEngine)
        , _pipelineManager(pipelineManager)
        , _resourceManager(resourceManager)
        , _mainThreadRunner(mainThreadRunner)
        , _editorRenderer(editorRenderer) {}

    ~EditorController() { _cleanup(); }

    EditorController(const EditorController& other) = delete;
    EditorController& operator=(const EditorController& other) = delete;
    EditorController(EditorController&& other) noexcept = delete;
    EditorController& operator=(EditorController&& other) noexcept = delete;

    void onMouseMove(const app::MouseMoveValue& value);

    void onMouseWheel(float delta);

    void onKeyEvent(const app::KeyEvent& keyEvent);

    void draw(const time::FrameTime& frameTime) noexcept;

    void load(const std::string& projectPath, std::function<void(bool)> onLoaded) noexcept;

    void cancelLoading() noexcept;

    sim::SimulationEngine* getSimulationEngine() noexcept { return _simulationEngine.get(); }

    const sim::SimulationEngine* getSimulationEngine() const noexcept { return _simulationEngine.get(); }

    gfx::AssetsLibrary* getAssetsLibrary() noexcept { return _assetsLibrary.get(); }

    const gfx::AssetsLibrary* getAssetsLibrary() const noexcept { return _assetsLibrary.get(); }

  private:
    dev::Logger _logger = dev::Logger("EditorController");

    const uint32_t _framesInFlight = vax::rhi::MAX_FRAMES_IN_FLIGHT;
    const uint32_t _drawableInstances = vax::rhi::MAX_DRAWABLE_INSTANCES;
    const uint32_t _maxCommands = 10000;
    const uint32_t _maxInstances = 10000;

    std::reference_wrapper<editor::WindowController> _windowController;
    std::reference_wrapper<rhi::VulkanEngine> _vkEngine;
    std::reference_wrapper<rhi::PipelineManager> _pipelineManager;
    std::reference_wrapper<rhi::ResourceManager> _resourceManager;
    std::reference_wrapper<core::ThreadRunner> _mainThreadRunner;
    std::reference_wrapper<gfx::EditorRenderer> _editorRenderer;

    std::unique_ptr<scene::SceneLoader> _sceneLoader;

    std::unique_ptr<project::ProjectLoader> _projectLoader;

    std::unique_ptr<scene::EditorScene> _editorScene;

    std::unique_ptr<sim::SimulationEngine> _simulationEngine;

    std::shared_ptr<gfx::AssetsLibrary> _assetsLibrary;

    void _cleanup() noexcept;
};
} // namespace vax::editor