#pragma once

#include "vulkanCommon.h"

namespace vax::rhi {

struct MemoryBarrier final {
    struct Gate final {
        VkPipelineStageFlags2 stageMask;
        VkAccessFlags2 accessMask;
    };

    explicit MemoryBarrier(Gate source, Gate destination) noexcept {
        VkMemoryBarrier2 barrier{
            .sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2,
            .pNext = nullptr,
            .srcStageMask = source.stageMask,
            .srcAccessMask = source.accessMask,
            .dstStageMask = destination.stageMask,
            .dstAccessMask = destination.accessMask,
        };
        _barrier = barrier;
    }

    ~MemoryBarrier() noexcept = default;

    VkMemoryBarrier2 vkMemoryBarrier() const noexcept { return _barrier; }

  private:
    VkMemoryBarrier2 _barrier{};
};

} // namespace vax::rhi