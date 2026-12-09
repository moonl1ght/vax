#include "textureLayoutTransition.h"
#include "barrier.h"
#include "barrierRoute.h"

using namespace vax;
using namespace vax::rhi;

void TextureLayoutTransition::transition(
    CommandBuffer& commandBuffer,
    Texture& texture,
    ImageBarrier::Layout layout,
    BarrierRoute barrierRoute,
    VkImageAspectFlags aspectMask
) const noexcept {
    rhi::Barrier barrier;
    rhi::ImageBarrier::SubresourceRange subresourceRange{
        .aspectMask = aspectMask,
        .baseMipLevel = 0,
        .levelCount = 1,
        .baseArrayLayer = 0,
        .layerCount = 1,
    };
    rhi::ImageBarrier imageBarrier(barrierRoute, layout, texture.image(), subresourceRange);
    barrier.addImageMemoryBarrier(imageBarrier);
    barrier.put(commandBuffer, VK_DEPENDENCY_BY_REGION_BIT);
}