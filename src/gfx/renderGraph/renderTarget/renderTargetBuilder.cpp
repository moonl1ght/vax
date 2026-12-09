#include "renderTargetBuilder.h"
#include "renderDestinationBuilder.h"

using namespace vax;
using namespace vax::gfx;
using namespace vax::rhi;

std::unique_ptr<RenderTarget> RenderTargetBuilder::buildForEditor(Swapchain& swapchain) noexcept {
    auto& queue = _queueManager.get().getMainGraphicsQueue();

    auto sceneOffscreenDestination = RenderDestinationBuilder::editorOffscreen(
        _device.get(),
        _descriptorRegistry.get(),
        _commandManager.get(),
        queue,
        swapchain.swapchainImageFormat,
        swapchain.swapchainExtent,
        _maxFramesInFlight
    );
    if (!sceneOffscreenDestination) {
        _logger.error("Failed to create main render destination!");
        return nullptr;
    }

    auto swapchainDestination = RenderDestinationBuilder::defaultSwapchain(
        _device.get(), _descriptorRegistry.get(), _commandManager.get(), queue, swapchain
    );
    if (!swapchainDestination) {
        _logger.error("Failed to create swapchain render destination!");
        return nullptr;
    }
    auto shadowSunDestination = RenderDestinationBuilder::shadowSunOffscreen(
        _device.get(),
        _descriptorRegistry.get(),
        _commandManager.get(),
        queue,
        swapchain.swapchainExtent,
        _maxFramesInFlight
    );
    if (!shadowSunDestination) {
        _logger.error("Failed to create shadow sun render destination!");
        return nullptr;
    }

    auto swapchainUIDestination = RenderDestinationBuilder::swapchainOverlay(
        _device.get(), _descriptorRegistry.get(), _commandManager.get(), queue, swapchain, VK_ATTACHMENT_LOAD_OP_LOAD
    );
    if (!swapchainUIDestination) {
        _logger.error("Failed to create swapchain UI render destination!");
        return nullptr;
    }

    auto swapchainUIClearDestination = RenderDestinationBuilder::swapchainOverlay(
        _device.get(), _descriptorRegistry.get(), _commandManager.get(), queue, swapchain, VK_ATTACHMENT_LOAD_OP_CLEAR
    );
    if (!swapchainUIClearDestination) {
        _logger.error("Failed to create swapchain UI clear render destination!");
        return nullptr;
    }

    std::unordered_map<std::string, std::unique_ptr<RenderDestination>> destinations;

    destinations["scene_offscreen"] = std::move(sceneOffscreenDestination);
    destinations["swapchain"] = std::move(swapchainDestination);
    destinations["swapchain_ui"] = std::move(swapchainUIDestination);
    destinations["swapchain_ui_clear"] = std::move(swapchainUIClearDestination);
    destinations["shadow_sun"] = std::move(shadowSunDestination);

    return std::make_unique<RenderTarget>(std::move(destinations));
}

std::unique_ptr<RenderTarget>
RenderTargetBuilder::buildForSimulation(VkFormat imageFormat, VkExtent2D extent) noexcept {
    return nullptr;
}
