#include "renderDestinationBuilder.h"
#include "gpuQueue.h"
#include "imageBarrier.h"
#include "textureLayoutTransition.h"
#include "vkUtils.h"

using namespace vax::rhi;
using namespace vax;

std::unique_ptr<RenderDestination> RenderDestinationBuilder::defaultSwapchain(
    const Device& device,
    DescriptorRegistry& descriptorRegistry,
    CommandManager& commandManager,
    GPUQueue& submitQueue,
    Swapchain& swapchain
) noexcept {
    auto builder = RenderDestinationBuilder(device, descriptorRegistry, 0);
    SwapchainAttachmentCreateInfo swapchainColorAttachment = {
        .swapchain = &swapchain,
        .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
        .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
        .clearValue = {.color = {.float32 = {1.0f, 1.0f, 1.0f, 1.0f}}},
    };
    ColorAttachmentCreateInfo depthAttachment = {
        .name = "depth",
        .format = VK_FORMAT_D32_SFLOAT,
        .size = math::SizeUI(swapchain.swapchainExtent),
        .imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
        .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
        .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
        .clearValue = {.depthStencil = {.depth = 0.0f, .stencil = 0}},
    };
    return builder.setSwapchainAttachment(swapchainColorAttachment)
        .setDepthAttachment(depthAttachment)
        .build(commandManager, submitQueue);
}

std::unique_ptr<RenderDestination> RenderDestinationBuilder::swapchainOverlay(
    const Device& device,
    DescriptorRegistry& descriptorRegistry,
    CommandManager& commandManager,
    GPUQueue& submitQueue,
    Swapchain& swapchain,
    VkAttachmentLoadOp loadOp
) noexcept {
    auto builder = RenderDestinationBuilder(device, descriptorRegistry, 0);
    SwapchainAttachmentCreateInfo swapchainColorAttachment = {
        .swapchain = &swapchain,
        .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        .loadOp = loadOp,
        .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
        .clearValue = {.color = {.float32 = {0.0f, 0.0f, 0.0f, 1.0f}}},
    };
    return builder.setSwapchainAttachment(swapchainColorAttachment).build(commandManager, submitQueue);
}

std::unique_ptr<RenderDestination> RenderDestinationBuilder::editorOffscreen(
    const Device& device,
    DescriptorRegistry& descriptorRegistry,
    CommandManager& commandManager,
    GPUQueue& submitQueue,
    VkFormat colorFormat,
    VkExtent2D extent,
    uint32_t maxFramesInFlight
) noexcept {
    auto builder = RenderDestinationBuilder(device, descriptorRegistry, maxFramesInFlight);
    ColorAttachmentCreateInfo colorAttachment = {
        .name = "color",
        .format = colorFormat,
        .size = math::SizeUI(extent),
        .imageUsageFlags = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
        .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
        .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
        .clearValue = {.color = {.float32 = {0.0f, 0.0f, 0.0f, 0.0f}}},
    };
    ColorAttachmentCreateInfo maskAttachment = {
        .name = "mask",
        .format = VK_FORMAT_R32_UINT,
        .size = math::SizeUI(extent),
        .imageUsageFlags = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
        .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
        .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
        .clearValue = {.color = {.uint32 = {0, 0, 0, 0}}},
    };
    ColorAttachmentCreateInfo depthAttachment = {
        .name = "depth",
        .format = VK_FORMAT_D32_SFLOAT,
        .size = math::SizeUI(extent),
        .imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
        .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
        .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
        .clearValue = {.depthStencil = {.depth = 0.0f, .stencil = 0}},
    };
    return builder.addColorAttachment(colorAttachment)
        .addColorAttachment(maskAttachment)
        .setDepthAttachment(depthAttachment)
        .build(commandManager, submitQueue);
}

std::unique_ptr<RenderDestination> RenderDestinationBuilder::shadowSunOffscreen(
    const Device& device,
    DescriptorRegistry& descriptorRegistry,
    CommandManager& commandManager,
    GPUQueue& submitQueue,
    VkExtent2D extent,
    uint32_t maxFramesInFlight
) noexcept {
    auto builder = RenderDestinationBuilder(device, descriptorRegistry, maxFramesInFlight);
    ColorAttachmentCreateInfo depthAttachment = {
        .name = "depth",
        .format = VK_FORMAT_D32_SFLOAT,
        .size = math::SizeUI(extent),
        .imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
        .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
        .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
        .clearValue = {.depthStencil = {.depth = 0.0f, .stencil = 0}},
    };
    return builder.setDepthAttachment(depthAttachment).build(commandManager, submitQueue);
}

std::unique_ptr<RenderDestination> RenderDestinationBuilder::oneTextureOffscreen(
    const Device& device,
    DescriptorRegistry& descriptorRegistry,
    CommandManager& commandManager,
    GPUQueue& submitQueue,
    VkFormat colorFormat,
    VkExtent2D extent,
    uint32_t maxFramesInFlight,
    bool addDepthAttachment
) noexcept {
    auto builder = RenderDestinationBuilder(device, descriptorRegistry, maxFramesInFlight);
    ColorAttachmentCreateInfo colorAttachment = {
        .name = "color",
        .format = colorFormat,
        .size = math::SizeUI(extent),
        .imageUsageFlags = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT,
        .imageLayout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
        .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
        .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
        .clearValue = {.color = {.float32 = {0.0f, 0.0f, 0.0f, 0.0f}}},
    };
    if (addDepthAttachment) {
        ColorAttachmentCreateInfo depthAttachment = {
            .name = "depth",
            .format = VK_FORMAT_D32_SFLOAT,
            .size = math::SizeUI(extent),
            .imageLayout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
            .loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR,
            .storeOp = VK_ATTACHMENT_STORE_OP_STORE,
            .clearValue = {.depthStencil = {.depth = 0.0f, .stencil = 0}},
        };
        return builder.addColorAttachment(colorAttachment)
            .setDepthAttachment(depthAttachment)
            .build(commandManager, submitQueue);
    }
    return builder.addColorAttachment(colorAttachment).build(commandManager, submitQueue);
}

RenderDestinationBuilder&
RenderDestinationBuilder::addColorAttachment(const ColorAttachmentCreateInfo& createInfo) noexcept {
    _colorAttachments.push_back(createInfo);
    return *this;
}

RenderDestinationBuilder&
RenderDestinationBuilder::setDepthAttachment(const ColorAttachmentCreateInfo& createInfo) noexcept {
    _depthAttachment = createInfo;
    return *this;
}

RenderDestinationBuilder& RenderDestinationBuilder::setSingleDepthAttachment(bool singleDepthAttachment) noexcept {
    _singleDepthAttachment = singleDepthAttachment;
    return *this;
}

RenderDestinationBuilder&
RenderDestinationBuilder::setSwapchainAttachment(const SwapchainAttachmentCreateInfo& createInfo) noexcept {
    if (!createInfo.swapchain) {
        _logger.error("Swapchain is required!");
        return *this;
    }
    _swapchainAttachment = createInfo;
    return *this;
}

std::unique_ptr<RenderDestination>
RenderDestinationBuilder::build(CommandManager& commandManager, GPUQueue& submitQueue) const noexcept {
    uint32_t swapchainFrameCount = _swapchainAttachment ? _swapchainAttachment->swapchain->swapchainImages.size() : 0;
    bool hasSwapchainAttachment = _swapchainAttachment ? true : false;

    std::optional<RenderDestination::SwapchainAttachment> swapchainAttachment;
    if (_swapchainAttachment) {
        swapchainAttachment = RenderDestination::SwapchainAttachment{
            .swapchain = _swapchainAttachment->swapchain,
        };
        for (uint32_t i = 0; i < swapchainFrameCount; ++i) {
            VkRenderingAttachmentInfo renderingAttachmentInfo{
                .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
                .imageView = _swapchainAttachment->swapchain->swapchainImageViews[i],
                .imageLayout = _swapchainAttachment->imageLayout,
                .loadOp = _swapchainAttachment->loadOp,
                .storeOp = _swapchainAttachment->storeOp,
                .clearValue = _swapchainAttachment->clearValue,
            };
            swapchainAttachment->renderingAttachmentInfos.push_back(renderingAttachmentInfo);
        }
    }

    std::unordered_map<std::string, std::vector<RenderDestination::ColorAttachment>> frameColorAttachments;
    frameColorAttachments.reserve(_maxFramesInFlight);
    for (uint32_t i = 0; i < _maxFramesInFlight; ++i) {
        for (const auto& colorAttachment : _colorAttachments) {
            RenderDestination::ColorAttachment renderDestinationColorAttachment;
            auto colorTexture = _textureFactory->createTexture(
                TextureFactory::TextureCreateInfo{
                .name = colorAttachment.name + "_" + std::to_string(i),
                .format = colorAttachment.format,
                .size = colorAttachment.size,
                .imageUsageFlags = colorAttachment.imageUsageFlags,
                }
            );
            if (!colorTexture) {
                _logger.error("Failed to create color texture!");
                return nullptr;
            }
            auto commandBuffer = commandManager.createSingleTimeCommandBuffer();
            rhi::ImageBarrier::Gate source{
                .stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
                .accessMask = VK_ACCESS_2_MEMORY_WRITE_BIT | VK_ACCESS_2_MEMORY_READ_BIT,
                .layout = VK_IMAGE_LAYOUT_UNDEFINED,
            };
            rhi::ImageBarrier::Gate destination{
                .stageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT,
                .accessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT,
                .layout = colorAttachment.imageLayout,
            };
            rhi::TextureLayoutTransition textureLayoutTransition;
            if (!commandBuffer.begin()) {
                _logger.error("Failed to begin command buffer!");
                return nullptr;
            }
            textureLayoutTransition.transition(commandBuffer, *colorTexture, source, destination);
            commandBuffer.end();
            commandBuffer.submitAndWait(submitQueue);
            VkRenderingAttachmentInfo colorAttachmentInfo{
                .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
                .imageView = colorTexture->imageView(),
                .imageLayout = colorAttachment.imageLayout,
                .loadOp = colorAttachment.loadOp,
                .storeOp = colorAttachment.storeOp,
                .clearValue = colorAttachment.clearValue,
            };
            renderDestinationColorAttachment.format = colorAttachment.format;
            renderDestinationColorAttachment.texture = std::move(colorTexture);
            renderDestinationColorAttachment.renderingAttachmentInfo = colorAttachmentInfo;
            frameColorAttachments[colorAttachment.name].push_back(std::move(renderDestinationColorAttachment));
        }
    }
    std::vector<RenderDestination::ColorAttachment> depthAttachments;
    if (_depthAttachment) {
        if (_singleDepthAttachment) {
            auto result = _createDepthAttachments(commandManager, submitQueue, depthAttachments);
            if (!result) {
                _logger.error("Failed to create depth attachment!");
                return nullptr;
            }
        } else {
            for (uint32_t i = 0; i < _maxFramesInFlight; ++i) {
                auto result = _createDepthAttachments(commandManager, submitQueue, depthAttachments);
                if (!result) {
                    _logger.error("Failed to create depth attachment!");
                    return nullptr;
                }
            }
        }
    }
    auto renderDestination = std::make_unique<RenderDestination>(_device.get());
    if (!renderDestination
             ->_fill(std::move(swapchainAttachment), std::move(frameColorAttachments), std::move(depthAttachments))) {
        _logger.error("Failed to fill render destination!");
        return nullptr;
    }
    return renderDestination;
}

bool RenderDestinationBuilder::_createDepthAttachments(
    CommandManager& commandManager,
    GPUQueue& submitQueue,
    std::vector<RenderDestination::ColorAttachment>& depthAttachments
) const noexcept {
    auto supportedDepthFormat = rhi::findSupportedFormat(
        _device.get().vkPhysicalDevice(),
        {_depthAttachment->format},
        VK_IMAGE_TILING_OPTIMAL,
        VK_FORMAT_FEATURE_DEPTH_STENCIL_ATTACHMENT_BIT
    );
    if (!supportedDepthFormat) {
        _logger.error("Failed to find supported depth format!");
        return false;
    }
    auto depthTexture = _textureFactory->createDepthTexture(*supportedDepthFormat, _depthAttachment->size);
    if (!depthTexture) {
        _logger.error("Failed to create depth texture!");
        return false;
    }
    rhi::TextureLayoutTransition textureLayoutTransition;
    auto commandBuffer = commandManager.createSingleTimeCommandBuffer();
    if (!commandBuffer.begin()) {
        _logger.error("Failed to begin command buffer!");
        return false;
    }
    rhi::ImageBarrier::Gate source{
        .stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
        .accessMask = VK_ACCESS_2_MEMORY_WRITE_BIT | VK_ACCESS_2_MEMORY_READ_BIT,
        .layout = VK_IMAGE_LAYOUT_UNDEFINED,
    };
    rhi::ImageBarrier::Gate destination{
        .stageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT,
        .accessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT,
        .layout = _depthAttachment->imageLayout,
    };
    textureLayoutTransition.transition(commandBuffer, *depthTexture, source, destination);
    commandBuffer.end();
    commandBuffer.submitAndWait(submitQueue);
    VkRenderingAttachmentInfo depthAttachmentInfo{
        .sType = VK_STRUCTURE_TYPE_RENDERING_ATTACHMENT_INFO,
        .imageView = depthTexture->imageView(),
        .imageLayout = _depthAttachment->imageLayout,
        .loadOp = _depthAttachment->loadOp,
        .storeOp = _depthAttachment->storeOp,
        .clearValue = _depthAttachment->clearValue,
    };
    RenderDestination::ColorAttachment renderDestinationDepthAttachment;
    renderDestinationDepthAttachment.format = *supportedDepthFormat;
    renderDestinationDepthAttachment.texture = std::move(depthTexture);
    renderDestinationDepthAttachment.renderingAttachmentInfo = depthAttachmentInfo;
    depthAttachments.push_back(std::move(renderDestinationDepthAttachment));

    return true;
}