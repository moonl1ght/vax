#pragma once

#include "logger.h"
#include "pipelineManager.h"
#include "renderPassGraph.h"
#include "renderStep.h"
#include "renderTarget.h"
#include "uiEngine.h"

namespace vax::gfx {
class RenderPassGraphBuilder final {
  public:
    RenderPassGraphBuilder(
        vax::rhi::Device& device,
        editor::WindowController& windowController,
        vax::rhi::PipelineManager& pipelineManager,
        editor::UIEngine& uiEngine,
        vax::rhi::ResourceManager& resourceManager
    )
        : _device(device)
        , _windowController(windowController)
        , _pipelineManager(pipelineManager)
        , _uiEngine(uiEngine)
        , _resourceManager(resourceManager) {}

    ~RenderPassGraphBuilder() = default;

    RenderPassGraphBuilder(const RenderPassGraphBuilder&) = delete;
    RenderPassGraphBuilder& operator=(const RenderPassGraphBuilder&) = delete;
    RenderPassGraphBuilder(RenderPassGraphBuilder&&) = delete;
    RenderPassGraphBuilder& operator=(RenderPassGraphBuilder&&) = delete;

    void prebuild(const gfx::RenderTarget& renderTarget);

    void updateSwapchainExtent(const VkExtent2D& swapchainExtent) { _swapchainExtent = swapchainExtent; }

    std::unique_ptr<RenderPassGraph> buildUIOnlyGraph(const gfx::RenderTarget& renderTarget);

    std::unique_ptr<RenderPassGraph> buildEditorSceneGraph(const gfx::RenderTarget& renderTarget);

  private:
    dev::Logger _logger = dev::Logger("RenderPassGraphBuilder");

    std::reference_wrapper<vax::rhi::Device> _device;
    std::reference_wrapper<editor::WindowController> _windowController;
    std::reference_wrapper<vax::rhi::PipelineManager> _pipelineManager;
    std::reference_wrapper<editor::UIEngine> _uiEngine;
    std::reference_wrapper<vax::rhi::ResourceManager> _resourceManager;

    std::unordered_map<std::string, std::shared_ptr<RenderStep>> _renderSteps;

    VkExtent2D _swapchainExtent;
};
} // namespace vax::gfx