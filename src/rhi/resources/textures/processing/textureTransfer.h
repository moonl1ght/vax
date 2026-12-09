#pragma once

#include <vector>

#include "buffer.h"
#include "commandBuffer.h"
#include "texture.h"
#include "vulkanCommon.h"

namespace vax::rhi {

class TextureTransfer final {
  public:
    explicit TextureTransfer() noexcept {}

    ~TextureTransfer() {}

    TextureTransfer(const TextureTransfer& other) = delete;
    TextureTransfer& operator=(const TextureTransfer& other) = delete;
    TextureTransfer(TextureTransfer&& other) noexcept = delete;
    TextureTransfer& operator=(TextureTransfer&& other) noexcept = delete;

    void copyBufferToTexture(
        rhi::CommandBuffer& commandBuffer,
        const rhi::AnyBuffer& buffer,
        rhi::Texture& texture,
        const std::vector<VkBufferImageCopy>& copyRegions,
        VkImageLayout imageLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL
    ) const noexcept;

    void copyBufferToTexture(
        rhi::CommandBuffer& commandBuffer,
        const rhi::AnyBuffer& buffer,
        rhi::Texture& texture,
        VkImageLayout imageLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL
    ) const noexcept;

    void loadStagingBuffer(rhi::CommandBuffer& commandBuffer, rhi::Texture& texture) const noexcept;
};

}; // namespace vax::rhi