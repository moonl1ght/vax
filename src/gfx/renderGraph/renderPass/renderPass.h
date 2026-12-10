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

    void runPass(const RunPassContext& context) override;

    void setRenderArea(VkRect2D renderArea) { _renderArea = renderArea; }

    void setRenderOffset(vax::math::Position2DFloat offset) { _offset = offset; }

    void addStep(std::shared_ptr<RenderStep> step) { _steps.push_back(std::move(step)); }

  protected:
    dev::Logger _logger;
    std::reference_wrapper<vax::rhi::Device> _device;

    vax::rhi::RenderDestination* _renderDestination;

    std::vector<std::shared_ptr<RenderStep>> _steps;

    std::string _debugName;
    VkRect2D _renderArea{};
    vax::math::Position2DFloat _offset = {0.0f, 0.0f};
    template <typename Work> void _pass(const RunPassContext& context, Work work) {
        std::vector<VkRenderingAttachmentInfo> colorAttachments;
        colorAttachments.reserve(_renderDestination->getNumberOfColorAttachments());
        if (auto swapchainAttachment = _renderDestination->getSwapchainAttachment()) {
            colorAttachments.push_back(swapchainAttachment->renderingAttachmentInfos[context.swapchainImageIndex]);
        }
        auto renderDestinationColorAttachments = _renderDestination->colorRenderingAttachmentInfos(context.frameIndex);
        for (const auto& colorAttachment : renderDestinationColorAttachments) {
            colorAttachments.push_back(colorAttachment);
        }
        auto depthAttachment = _renderDestination->depthRenderingAttachmentInfo(context.frameIndex);
        if (!_debugName.empty()) {
            VkDebugUtilsLabelEXT label{
                .sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_LABEL_EXT,
                .pLabelName = _debugName.data(),
            };
            rhi::pfnCmdBeginDebugUtilsLabelEXT(context.commandBuffer.vkCommandBuffer, &label);
        }
        VkRenderingInfo renderingInfo{
            .sType = VK_STRUCTURE_TYPE_RENDERING_INFO,
            .renderArea = _renderArea,
            .layerCount = 1,
            .colorAttachmentCount = static_cast<uint32_t>(colorAttachments.size()),
            .pColorAttachments = colorAttachments.data(),
            .pDepthAttachment = depthAttachment ? &depthAttachment.value() : nullptr,
        };
        vkCmdBeginRendering(context.commandBuffer.vkCommandBuffer, &renderingInfo);
        work();
        vkCmdEndRendering(context.commandBuffer.vkCommandBuffer);
        if (!_debugName.empty()) {
            rhi::pfnCmdEndDebugUtilsLabelEXT(context.commandBuffer.vkCommandBuffer);
        }
    }

    void _setViewportAndScissor(vax::rhi::CommandBuffer& commandBuffer, VkExtent2D extent);
};

} // namespace vax::gfx