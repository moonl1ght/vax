#include "commandBuffer.h"
#include "vkUtils.h"

using namespace vax::rhi;

bool vax::rhi::CommandBuffer::begin() {
    VkCommandBufferBeginInfo beginInfo{
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO,
        .flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT,
    };
    auto result = VK_CHECK(vkBeginCommandBuffer(vkCommandBuffer, &beginInfo));
    if (result) {
        _isBegun = true;
        return true;
    } else {
        _logger.error("Failed to begin command buffer!");
        return false;
    }
}

bool vax::rhi::CommandBuffer::end() {
    auto result = VK_CHECK(vkEndCommandBuffer(vkCommandBuffer));
    if (result) {
        _isBegun = false;
        return true;
    } else {
        _logger.error("Failed to end command buffer!");
        return false;
    }
}

void vax::rhi::CommandBuffer::submitAndWait(GPUQueue& queue) {
    const VkCommandBufferSubmitInfo cmdInfo{
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_SUBMIT_INFO,
        .commandBuffer = vkCommandBuffer,
        .deviceMask = 0,
    };
    VkSubmitInfo2 submitInfo{
        .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO_2,
        .commandBufferInfoCount = 1,
        .pCommandBufferInfos = &cmdInfo,
    };
    queue.submit(submitInfo, VK_NULL_HANDLE);
    queue.waitIdle();
}

void vax::rhi::CommandBuffer::reset() { vkResetCommandBuffer(vkCommandBuffer, 0); }

bool vax::rhi::CommandBuffer::bindPipeline(const Pipeline* pipeline, VkPipelineBindPoint bindPoint) {
    if (pipeline == nullptr) {
        _logger.error("Failed to bind pipeline!");
        return false;
    }
    vkCmdBindPipeline(vkCommandBuffer, bindPoint, pipeline->vkPipeline);
    return true;
}