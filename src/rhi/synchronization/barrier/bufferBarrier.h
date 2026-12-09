#pragma once

#include "vulkanCommon.h"

namespace vax::rhi {

struct BufferBarrier final {
    struct Gate final {
        VkPipelineStageFlags2 stageMask;
        VkAccessFlags2 accessMask;
        uint32_t queueFamilyIndex;
    };

    explicit BufferBarrier(
        VkBuffer buffer, Gate source, Gate destination, VkDeviceSize offset, VkDeviceSize size
    ) noexcept {
        VkBufferMemoryBarrier2 barrier{
            .sType = VK_STRUCTURE_TYPE_BUFFER_MEMORY_BARRIER_2,
            .pNext = nullptr,
            .srcStageMask = source.stageMask,
            .srcAccessMask = source.accessMask,
            .dstStageMask = destination.stageMask,
            .dstAccessMask = destination.accessMask,
            .srcQueueFamilyIndex = source.queueFamilyIndex,
            .dstQueueFamilyIndex = destination.queueFamilyIndex,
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