#include "barrierPass.h"
#include "barrier.h"
#include "swapchain.h"

using namespace vax;
using namespace vax::gfx;

void BarrierPass::runPass(const RunPassContext& context) {
    rhi::Barrier barrier;
    for (const auto& swapchainTransition : _swapchainTransitions) {
        if (swapchainTransition.imageViews.empty()) {
            continue;
        }
        rhi::ImageBarrier imageBarrier(
            swapchainTransition.sourceGate,
            swapchainTransition.destinationGate,
            swapchainTransition.imageViews[context.swapchainImageIndex],
            rhi::ImageBarrier::SubresourceRange()
        );
        barrier.addImageMemoryBarrier(imageBarrier);
    }
    for (const auto& textureTransition : _textureTransitions) {
        if (textureTransition.textures.empty()) {
            continue;
        }
        auto readIndex = textureTransition.textures.size() - 1 < context.frameIndex ? 0 : context.frameIndex;
        rhi::ImageBarrier imageBarrier(
            textureTransition.sourceGate,
            textureTransition.destinationGate,
            textureTransition.textures[readIndex]->image(),
            rhi::ImageBarrier::SubresourceRange{.aspectMask = textureTransition.aspectMask}
        );
        barrier.addImageMemoryBarrier(imageBarrier);
    }
    barrier.put(context.commandBuffer, VK_DEPENDENCY_BY_REGION_BIT);
}