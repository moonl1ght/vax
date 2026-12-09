#pragma once

#include "vulkanCommon.h"

namespace vax::rhi {

struct BarrierSource final {
    VkPipelineStageFlags2 stageMask;
    VkAccessFlags2 acessMask;
};

struct BarrierDestination final {
    VkPipelineStageFlags2 stageMask;
    VkAccessFlags2 accessMask;
};

struct BarrierRoute final {
    static BarrierRoute global() noexcept {
        static const BarrierSource source = {
            .stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
            .acessMask = VK_ACCESS_2_MEMORY_WRITE_BIT,
        };
        static const BarrierDestination destination = {
            .stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
            .accessMask = VK_ACCESS_2_MEMORY_WRITE_BIT | VK_ACCESS_2_MEMORY_READ_BIT,
        };
        return BarrierRoute{source, destination};
    };

    BarrierSource source;
    BarrierDestination destination;
};

} // namespace vax::rhi