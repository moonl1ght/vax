#pragma once

#include "barrierRoute.h"
#include "vulkanCommon.h"

namespace vax::rhi {

struct ImageBarrier final {
  public:
    struct Layout final {
        static Layout undefinedToTransfer() {
            return {.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED, .newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL};
        }

        static Layout transferToShaderReadOnly() {
            return {
                .oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, .newLayout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL
            };
        }

        VkImageLayout oldLayout;
        VkImageLayout newLayout;
    };

    struct SubresourceRange final {
        VkImageAspectFlags aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        uint32_t baseMipLevel = 0;
        uint32_t levelCount = 1;
        uint32_t baseArrayLayer = 0;
        uint32_t layerCount = 1;
    };

    explicit ImageBarrier(
        BarrierRoute barrierRoute, Layout layout, VkImage image, SubresourceRange subresourceRange
    ) noexcept {
        VkImageMemoryBarrier2 barrier{
            .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
            .pNext = nullptr,
            .srcStageMask = barrierRoute.source.stageMask,
            .srcAccessMask = barrierRoute.source.acessMask,
            .dstStageMask = barrierRoute.destination.stageMask,
            .dstAccessMask = barrierRoute.destination.accessMask,
            .oldLayout = layout.oldLayout,
            .newLayout = layout.newLayout,
            .image = image,
            .subresourceRange = {
            .aspectMask = subresourceRange.aspectMask,
            .baseMipLevel = subresourceRange.baseMipLevel,
            .levelCount = subresourceRange.levelCount,
            .baseArrayLayer = subresourceRange.baseArrayLayer,
            .layerCount = subresourceRange.layerCount,
            },
        };
        _barrier = barrier;
    }

    ~ImageBarrier() noexcept = default;

    VkImageMemoryBarrier2 vkImageMemoryBarrier() const noexcept { return _barrier; }

  private:
    VkImageMemoryBarrier2 _barrier{};
};

} // namespace vax::rhi