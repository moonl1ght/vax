#include "renderEngine.h"
#include "paths.h"
#include "rendererConfigLoader.h"

using namespace vax::gfx;

bool RenderEngine::setup(editor::Editor* editor) noexcept {
    auto rendererConfigLoader = RendererConfigLoader();
    auto rendererSetupContext = rendererConfigLoader.loadConfig(RES_PATH("configs/editorRendererConfig.json"));
    if (!rendererSetupContext) {
        _logger.error("Failed to load renderer config");
        return false;
    }
    if (!rendererSetupContext->rendererConfig.swapchainConfig) {
        _logger.error("Swapchain config is not set");
        return false;
    }
    _vkEngine = std::make_unique<rhi::VulkanEngine>();
    if (!_vkEngine->createInstance()) {
        return false;
    }
    if (editor) {
        auto mainWindow = editor->windowController().getWindow(0);
        auto vkWindow = std::make_unique<rhi::VulkanWindow>();
        if (!vkWindow->setup(_vkEngine->instance, mainWindow->sdlWindow())) {
            return false;
        }
        if (!_vkEngine->setup(vkWindow->surface())) {
            return false;
        }
        vkWindow->createSwapchain(
            *_vkEngine->device,
            mainWindow->width,
            mainWindow->height,
            VK_PRESENT_MODE_FIFO_KHR,
            *rendererSetupContext->rendererConfig.swapchainConfig
        );
        mainWindow->attachVkWindow(std::move(vkWindow));
    } else {
        if (!_vkEngine->setup(VK_NULL_HANDLE)) {
            return false;
        }
    }

    auto& descriptorRegistry = _vkEngine->pipelineManager->descriptorRegistry();
    _resourceManager = std::make_unique<vax::rhi::ResourceManager>(*_vkEngine->device, descriptorRegistry);
    if (!_resourceManager->setup()) {
        return false;
    }

    if (!editor) {
        _logger.failure("Headless rendering is not supported yet!");
        return false;
    }
    editor->createUIEngine(*_vkEngine);
    _editorRenderer = std::make_unique<gfx::EditorRenderer>(
        *_vkEngine, *_resourceManager, editor->windowController(), editor->uiEngine()
    );
    _editorRenderer->setup(*rendererSetupContext);
    _logger.success("Rendering engine setup complete!");
    return true;
}

void RenderEngine::waitIdle() noexcept { _vkEngine->device->waitIdle(); }

void RenderEngine::cleanup() noexcept {
    _logger.info("Starting rendering engine cleanup...");
    _editorRenderer = nullptr;
    _simulationRenderer = nullptr;
    _resourceManager = nullptr;
    _vkEngine->cleanup();
    _vkEngine = nullptr;
    _logger.success("Rendering engine cleanup complete!");
}