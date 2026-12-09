#pragma once

#include "commandBuffer.h"
#include "imageBarrier.h"
#include "texture.h"
#include "vulkanCommon.h"

namespace vax::rhi {

struct TextureLayoutTransition final {
    void transition(
        CommandBuffer& commandBuffer,
        Texture& texture,
        ImageBarrier::Gate source,
        ImageBarrier::Gate destination,
        VkImageAspectFlags aspectMask = VK_IMAGE_ASPECT_COLOR_BIT
    ) const noexcept;
};

} // namespace vax::rhi