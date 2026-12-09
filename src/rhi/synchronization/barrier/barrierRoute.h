#pragma once

#include "vulkanCommon.h"

namespace vax::rhi {

struct BarrierRoute final {
    struct Gate final {
        VkPipelineStageFlags2 stageMask;
        VkAccessFlags2 accessMask;
    };

    static BarrierRoute global() noexcept {
        static const Gate source = {
            .stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
            .accessMask = VK_ACCESS_2_MEMORY_WRITE_BIT,
        };
        static const Gate destination = {
            .stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
            .accessMask = VK_ACCESS_2_MEMORY_WRITE_BIT | VK_ACCESS_2_MEMORY_READ_BIT,
        };
        return BarrierRoute{source, destination};
    };

    Gate source;
    Gate destination;
};

} // namespace vax::rhi