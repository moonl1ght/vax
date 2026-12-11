#pragma once

#include <optional>

#include "commandManager.h"
#include "descriptorRegistry.h"
#include "device.h"
#include "gpuQueue.h"
#include "logger.h"
#include "renderDestination.h"
#include "swapchain.h"
#include "textureFactory.h"

namespace vax::rhi {

class RenderDestinationBuilder final {
  public:
    struct SwapchainAttachmentCreateInfo final {
        Swapchain* swapchain;
        VkImageLayout imageLayout;
        VkAttachmentLoadOp loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        VkAttachmentStoreOp storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        VkClearValue clearValue;
    };

    struct ColorAttachmentCreateInfo final {
        std::string name;
        VkFormat format;
        math::SizeUI size = math::SizeUI::zero();
        VkImageUsageFlags imageUsageFlags;
        VkImageLayout imageLayout;
        VkAttachmentLoadOp loadOp = VK_ATTACHMENT_LOAD_OP_CLEAR;
        VkAttachmentStoreOp storeOp = VK_ATTACHMENT_STORE_OP_STORE;
        VkClearValue clearValue;
    };

    static std::unique_ptr<RenderDestination> defaultSwapchain(
        const Device& device,
        DescriptorRegistry& descriptorRegistry,
        CommandManager& commandManager,
        GPUQueue& submitQueue,
        Swapchain& swapchain
    ) noexcept;

    static std::unique_ptr<RenderDestination> swapchainOverlay(
        const Device& device,
        DescriptorRegistry& descriptorRegistry,
        CommandManager& commandManager,
        GPUQueue& submitQueue,
        Swapchain& swapchain,
        VkAttachmentLoadOp loadOp
    ) noexcept;

    static std::unique_ptr<RenderDestination> editorOffscreen(
        const Device& device,
        DescriptorRegistry& descriptorRegistry,
        CommandManager& commandManager,
        GPUQueue& submitQueue,
        VkFormat colorFormat,
        VkExtent2D extent,
        uint32_t maxFramesInFlight
    ) noexcept;

    static std::unique_ptr<RenderDestination> shadowSunOffscreen(
        const Device& device,
        DescriptorRegistry& descriptorRegistry,
        CommandManager& commandManager,
        GPUQueue& submitQueue,
        VkExtent2D extent,
        uint32_t maxFramesInFlight
    ) noexcept;

    static std::unique_ptr<RenderDestination> oneTextureOffscreen(
        const Device& device,
        DescriptorRegistry& descriptorRegistry,
        CommandManager& commandManager,
        GPUQueue& submitQueue,
        VkFormat colorFormat,
        VkExtent2D extent,
        uint32_t maxFramesInFlight,
        bool addDepthAttachment = false
    ) noexcept;

    explicit RenderDestinationBuilder(
        const rhi::Device& device, rhi::DescriptorRegistry& descriptorRegistry, uint32_t maxFramesInFlight
    ) noexcept
        : _device(device)
        , _maxFramesInFlight(maxFramesInFlight) {
        _textureFactory = std::make_unique<TextureFactory>(device, descriptorRegistry);
    };

    ~RenderDestinationBuilder() = default;

    RenderDestinationBuilder(const RenderDestinationBuilder& other) = delete;
    RenderDestinationBuilder& operator=(const RenderDestinationBuilder& other) = delete;
    RenderDestinationBuilder(RenderDestinationBuilder&& other) noexcept = delete;
    RenderDestinationBuilder& operator=(RenderDestinationBuilder&& other) noexcept = delete;

    RenderDestinationBuilder& addColorAttachment(const ColorAttachmentCreateInfo& createInfo) noexcept;

    RenderDestinationBuilder& setSwapchainAttachment(const SwapchainAttachmentCreateInfo& createInfo) noexcept;

    RenderDestinationBuilder& setDepthAttachment(const ColorAttachmentCreateInfo& createInfo) noexcept;

    RenderDestinationBuilder& setSingleDepthAttachment(bool singleDepthAttachment) noexcept;

    std::unique_ptr<RenderDestination> build(CommandManager& commandManager, GPUQueue& submitQueue) const noexcept;

  private:
    dev::Logger _logger = dev::Logger("RenderDestinationBuilder");

    uint32_t _maxFramesInFlight;

    bool _singleDepthAttachment = true;

    std::reference_wrapper<const rhi::Device> _device;

    std::unique_ptr<rhi::TextureFactory> _textureFactory = nullptr;

    std::vector<ColorAttachmentCreateInfo> _colorAttachments;

    std::optional<ColorAttachmentCreateInfo> _depthAttachment;

    std::optional<SwapchainAttachmentCreateInfo> _swapchainAttachment;

    bool _createDepthAttachments(
        CommandManager& commandManager,
        GPUQueue& submitQueue,
        std::vector<RenderDestination::ColorAttachment>& depthAttachments
    ) const noexcept;
};

} // namespace vax::rhi