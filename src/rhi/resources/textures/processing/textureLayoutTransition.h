#pragma once

#include "barrierRoute.h"
#include "commandBuffer.h"
#include "imageBarrier.h"
#include "texture.h"
#include "vulkanCommon.h"

namespace vax::rhi {

struct TextureLayoutTransition final {
    void transition(
        CommandBuffer& commandBuffer,
        Texture& texture,
        ImageBarrier::Layout layout,
        BarrierRoute barrierRoute = BarrierRoute::global(),
        VkImageAspectFlags aspectMask = VK_IMAGE_ASPECT_COLOR_BIT
    ) const noexcept;
};

} // namespace vax::rhi