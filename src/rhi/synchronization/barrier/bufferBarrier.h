#pragma once

#include "barrierRoute.h"
#include "vulkanCommon.h"

namespace vax::rhi {

struct BufferBarrier final {
    explicit BufferBarrier(
        VkBuffer buffer,
        BarrierRoute barrierRoute,
        uint32_t srcQueueFamilyIndex,
        uint32_t dstQueueFamilyIndex,
        VkDeviceSize offset,
        VkDeviceSize size
    ) noexcept {
        VkBufferMemoryBarrier2 barrier{
            .sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER_2,
            .pNext = nullptr,
            .srcStageMask = barrierRoute.source.stageMask,
            .srcAccessMask = barrierRoute.source.accessMask,
            .dstStageMask = barrierRoute.destination.stageMask,
            .dstAccessMask = barrierRoute.destination.accessMask,
            .srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED,
            .buffer = buffer,
            .offset = offset,
            .size = size,
        };
        _barrier = barrier;
    }

    ~BufferBarrier() noexcept = default;

    VkBufferMemoryBarrier2 vkBufferMemoryBarrier() const noexcept { return _barrier; }

  private:
    VkBufferMemoryBarrier2 _barrier{};
};

} // namespace vax::rhi