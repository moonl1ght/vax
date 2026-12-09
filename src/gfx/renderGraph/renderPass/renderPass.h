#pragma once

#include "commandBuffer.h"
#include "device.h"
#include "passNode.h"
#include "renderDestination.h"
#include "renderStep.h"
#include "vaxMath.h"

namespace vax::gfx {

class RenderPass : public PassNode {
  public:
    RenderPass(
        std::string_view id,
        vax::rhi::Device& device,
        std::string_view debugName,
        vax::rhi::RenderDestination* renderDestination
    ) noexcept
        : PassNode(id)
        , _device(device)
        , _logger(dev::Logger(std::string(debugName)))
        , _debugName(debugName)
        , _renderDestination(renderDestination) {};

    virtual ~RenderPass() = default;

    RenderPass(const RenderPass&) = delete;
    RenderPass(RenderPass&&) = default;
    RenderPass& operator=(const RenderPass&) = delete;
    RenderPass& operator=(RenderPass&&) = default;

    void runPass(RunPassInfo& runPassInfo) override;

    void setRenderArea(VkRect2D renderArea) { _renderArea = renderArea; }

    void setRenderToSwapchain(bool renderToSwapchain) { _renderToSwapchain = renderToSwapchain; }

    void setRenderOffset(vax::math::Position2DFloat offset) { _offset = offset; }

    void addStep(std::shared_ptr<RenderStep> step) { _steps.push_back(std::move(step)); }

    void setOutputImageIndex(size_t outputImageIndex) { _outputImageIndex = outputImageIndex; }

    void setWaitForPreviousColorWrites(bool wait) { _waitForPreviousColorWrites = wait; }

  protected:
    dev::Logger _logger;
    std::reference_wrapper<vax::rhi::Device> _device;

    vax::rhi::RenderDestination* _renderDestination;

    std::vector<std::shared_ptr<RenderStep>> _steps;

    std::string _debugName;
    VkRect2D _renderArea{};
    bool _renderToSwapchain = false;
    vax::math::Position2DFloat _offset = {0.0f, 0.0f};
    size_t _outputImageIndex = 0;
    bool _waitForPreviousColorWrites = false;

    template <typename Work> void _pass(RunPassInfo& runPassInfo, Work work) {
        auto imageIndex = _renderToSwapchain ? runPassInfo.imageIndices[_outputImageIndex] : runPassInfo.frameIndex;
        auto colorAttachments = _renderDestination->colorRenderingAttachmentInfos(imageIndex);
        auto depthAttachment = _renderDestination->depthRenderingAttachmentInfo(imageIndex);
        auto depthAttachmentPtr = depthAttachment.has_value() ? &depthAttachment.value() : VK_NULL_HANDLE;
        if (!_debugName.empty()) {
            VkDebugUtilsLabelEXT label{
                .sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_LABEL_EXT,
                .pLabelName = _debugName.data(),
            };
            rhi::pfnCmdBeginDebugUtilsLabelEXT(runPassInfo.commandBuffer.vkCommandBuffer, &label);
        }
        if (_waitForPreviousColorWrites) {
            VkMemoryBarrier2 colorBarrier{
                .sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2,
                .srcStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                .srcAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                .dstStageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                .dstAccessMask = VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
            };
            VkDependencyInfo dependencyInfo{
                .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
                .memoryBarrierCount = 1,
                .pMemoryBarriers = &colorBarrier,
            };
            vkCmdPipelineBarrier2(runPassInfo.commandBuffer.vkCommandBuffer, &dependencyInfo);
        }
        VkRenderingInfo renderingInfo{
            .sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
            .renderArea = _renderArea,
            .layerCount = 1,
            .colorAttachmentCount = static_cast<uint32_t>(colorAttachments.size()),
            .pColorAttachments = colorAttachments.data(),
            .pDepthAttachment = depthAttachmentPtr,
        };
        vkCmdBeginRendering(runPassInfo.commandBuffer.vkCommandBuffer, &renderingInfo);
        work();
        vkCmdEndRendering(runPassInfo.commandBuffer.vkCommandBuffer);
        if (!_debugName.empty()) {
            rhi::pfnCmdEndDebugUtilsLabelEXT(runPassInfo.commandBuffer.vkCommandBuffer);
        }
    }

    void _setViewportAndScissor(vax::rhi::CommandBuffer& commandBuffer, VkExtent2D extent);
};

} // namespace vax::gfx