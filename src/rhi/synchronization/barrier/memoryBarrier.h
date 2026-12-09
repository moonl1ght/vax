#pragma once

#include "barrierRoute.h"
#include "vulkanCommon.h"

namespace vax::rhi {

struct MemoryBarrier final {
    explicit MemoryBarrier(BarrierRoute barrierRoute) noexcept {
        VkMemoryBarrier2 barrier{
            .sType = VK_STRUCTURE_TYPE_MEMORY_BARRIER_2,
            .pNext = nullptr,
            .srcStageMask = barrierRoute.source.stageMask,
            .srcAccessMask = barrierRoute.source.accessMask,
            .dstStageMask = barrierRoute.destination.stageMask,
            .dstAccessMask = barrierRoute.destination.accessMask,
        };
        _barrier = barrier;
    }

    ~MemoryBarrier() noexcept = default;

    VkMemoryBarrier2 vkMemoryBarrier() const noexcept { return _barrier; }

  private:
    VkMemoryBarrier2 _barrier{};
};

} // namespace vax::rhi