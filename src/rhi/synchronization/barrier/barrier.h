#pragma once

#include "vulkanCommon.h"

#include "bufferBarrier.h"
#include "commandBuffer.h"
#include "imageBarrier.h"
#include "memoryBarrier.h"

namespace vax::rhi {

class Barrier final {
  public:
    explicit Barrier() noexcept {};

    ~Barrier() noexcept = default;

    Barrier& operator=(const Barrier& other) noexcept = delete;
    Barrier(const Barrier& other) noexcept = delete;
    Barrier(Barrier&& other) noexcept = delete;
    Barrier& operator=(Barrier&& other) noexcept = delete;

    void put(CommandBuffer& commandBuffer, VkDependencyFlags dependencyFlags) noexcept {
        VkDependencyInfo dependencyInfo{
            .sType = VK_STRUCTURE_TYPE_DEPENDENCY_INFO,
            .dependencyFlags = dependencyFlags,
            .memoryBarrierCount = static_cast<uint32_t>(_memoryBarriers.size()),
            .pMemoryBarriers = _memoryBarriers.data(),
            .bufferMemoryBarrierCount = static_cast<uint32_t>(_bufferMemoryBarriers.size()),
            .pBufferMemoryBarriers = _bufferMemoryBarriers.data(),
            .imageMemoryBarrierCount = static_cast<uint32_t>(_imageMemoryBarriers.size()),
            .pImageMemoryBarriers = _imageMemoryBarriers.data(),
        };
        vkCmdPipelineBarrier2(commandBuffer.vkCommandBuffer, &dependencyInfo);
    }

    void addImageMemoryBarrier(ImageBarrier imageBarrier) noexcept {
        _imageMemoryBarriers.push_back(imageBarrier.vkImageMemoryBarrier());
    }

    void addBufferMemoryBarrier(BufferBarrier bufferBarrier) noexcept {
        _bufferMemoryBarriers.push_back(bufferBarrier.vkBufferMemoryBarrier());
    }

    void addMemoryBarrier(MemoryBarrier memoryBarrier) noexcept {
        _memoryBarriers.push_back(memoryBarrier.vkMemoryBarrier());
    }

  private:
    std::vector<VkImageMemoryBarrier2> _imageMemoryBarriers;
    std::vector<VkBufferMemoryBarrier2> _bufferMemoryBarriers;
    std::vector<VkMemoryBarrier2> _memoryBarriers;
};

} // namespace vax::rhi