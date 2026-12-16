#include "renderTargetBuilder.h"
#include "renderDestinationBuilder.h"

using namespace vax;
using namespace vax::gfx;
using namespace vax::rhi;

std::unique_ptr<RenderTarget>
RenderTargetBuilder::buildForEditor(Swapchain& swapchain, const Pipelines& pipelines) noexcept {
    auto& queue = _queueManager.get().getMainGraphicsQueue();

    std::unordered_map<std::string, std::unique_ptr<RenderDestination>> destinations;

    for (const auto& [name, config] : pipelines.renderDestinations) {
        auto destination = RenderDestinationBuilder::fromConfig(
            _device.get(),
            _descriptorRegistry.get(),
            _commandManager.get(),
            queue,
            config,
            pipelines.colorBlendStates,
            pipelines.attachments,
            &swapchain,
            _maxFramesInFlight
        );
        if (!destination) {
            _logger.error("Failed to create render destination!");
            return nullptr;
        }
        destinations[name] = std::move(destination);
    }

    return std::make_unique<RenderTarget>(std::move(destinations));
}

std::unique_ptr<RenderTarget>
RenderTargetBuilder::buildForSimulation(VkFormat imageFormat, VkExtent2D extent) noexcept {
    return nullptr;
}
