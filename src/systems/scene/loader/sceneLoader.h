#pragma once

#include <atomic>
#include <memory>

#include "assetsLibrary.h"
#include "editorScene.h"
#include "logger.h"
#include "pipelineManager.h"
#include "resourceManager.h"
#include "sceneConfig.h"
#include "simulationScene.h"
#include "textureGpuUploader.h"
#include "thread.h"
#include "threadRunner.h"
#include "urdfLoader.h"
#include "vkEngine.h"

namespace vax::scene {

class SceneLoader final {
  public:
    struct LoadingResult final {
        std::unique_ptr<scene::EditorScene> editorScene;
        std::unique_ptr<scene::SimulationScene> simulationScene;
        std::shared_ptr<gfx::AssetsLibrary> assetsLibrary;
    };

    using LoadingCallback = std::function<void(std::optional<LoadingResult>)>;

    SceneLoader(
        vax::rhi::VulkanEngine& vkEngine,
        vax::rhi::PipelineManager& pipelineManager,
        vax::rhi::ResourceManager& resourceManager,
        core::ThreadRunner& mainThreadRunner,
        uint32_t framesInFlight,
        uint32_t drawableInstances
    )
        : _vkEngine(vkEngine)
        , _pipelineManager(pipelineManager)
        , _resourceManager(resourceManager)
        , _mainThreadRunner(mainThreadRunner)
        , _framesInFlight(framesInFlight)
        , _drawableInstances(drawableInstances) {
        _textureGpuUploader = std::make_unique<vax::rhi::TextureGpuUploader>();
    }

    ~SceneLoader() { cancel(); }

    SceneLoader(const SceneLoader& other) = delete;
    SceneLoader& operator=(const SceneLoader& other) = delete;
    SceneLoader(SceneLoader&& other) noexcept = delete;
    SceneLoader& operator=(SceneLoader&& other) noexcept = delete;

    void asyncLoadScene(const std::string& path, LoadingCallback callback);

    void asyncLoadScene(const scene::SceneConfig& config, LoadingCallback callback);

    void cancel() noexcept { _isCancelRequested.store(true); }

  private:
    dev::Logger _logger = dev::Logger("SceneLoader");

    const uint32_t _framesInFlight;
    const uint32_t _drawableInstances;

    std::reference_wrapper<vax::rhi::VulkanEngine> _vkEngine;
    std::reference_wrapper<vax::rhi::PipelineManager> _pipelineManager;
    std::reference_wrapper<vax::rhi::ResourceManager> _resourceManager;
    std::reference_wrapper<core::ThreadRunner> _mainThreadRunner;

    std::unique_ptr<vax::rhi::TextureGpuUploader> _textureGpuUploader;
    std::unique_ptr<vax::droid::UrdfLoader> _urdfLoader = nullptr;

    std::atomic<bool> _isCancelRequested = false;

    core::Thread _loadThread;

    std::optional<scene::SceneConfig> _loadSceneConfig(const std::string& path);

    void _loadInBackground(const scene::SceneConfig& config, LoadingCallback callback);

    std::shared_ptr<gfx::AssetsLibrary> _loadAssetsLibrary(const scene::SceneConfig& config);

    std::unique_ptr<SimulationScene>
    _buildSimulationScene(const scene::SceneConfig& config, gfx::AssetsLibrary& assetsLibrary);

    std::unique_ptr<EditorScene>
    _buildEditorScene(const scene::SceneConfig& config, const gfx::AssetsLibrary& assetsLibrary);

    void _uploadPendingTextures();

    void _deliver(LoadingCallback callback, std::optional<LoadingResult> result);
};

} // namespace vax::scene