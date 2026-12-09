#include "textureTransfer.h"
#include "imageBarrier.h"
#include "textureLayoutTransition.h"

using namespace vax;
using namespace vax::rhi;

void TextureTransfer::copyBufferToTexture(
    rhi::CommandBuffer& commandBuffer, const rhi::AnyBuffer& buffer, rhi::Texture& texture, VkImageLayout imageLayout
) const noexcept {
    VkBufferImageCopy region{
        .bufferOffset = 0,
        .bufferRowLength = 0,
        .bufferImageHeight = 0,
        .imageSubresource =
            {.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT, .mipLevel = 0, .baseArrayLayer = 0, .layerCount = 1},
        .imageOffset = {0, 0, 0},
        .imageExtent = {texture.width(), texture.height(), 1}
    };

    copyBufferToTexture(commandBuffer, buffer, texture, {region}, imageLayout);
}

void TextureTransfer::copyBufferToTexture(
    rhi::CommandBuffer& commandBuffer,
    const rhi::AnyBuffer& buffer,
    rhi::Texture& texture,
    const std::vector<VkBufferImageCopy>& copyRegions,
    VkImageLayout imageLayout
) const noexcept {
    vkCmdCopyBufferToImage(
        commandBuffer.vkCommandBuffer,
        buffer.vkBuffer(),
        texture.image(),
        imageLayout,
        static_cast<uint32_t>(copyRegions.size()),
        copyRegions.data()
    );
}

void TextureTransfer::loadStagingBuffer(rhi::CommandBuffer& commandBuffer, rhi::Texture& texture) const noexcept {
    auto& stagingBuffer = texture.getStagingBuffer();
    if (!stagingBuffer) {
        return;
    }
    rhi::TextureLayoutTransition textureLayoutTransition;
    auto undefinedGate = ImageBarrier::Gate::globalUndefined();
    auto transferGate = ImageBarrier::Gate::globalTransfer();
    auto shaderReadOnlyGate = ImageBarrier::Gate::globalShaderReadOnly();
    textureLayoutTransition.transition(commandBuffer, texture, undefinedGate, transferGate);
    if (stagingBuffer->copyRegions.empty()) {
        copyBufferToTexture(commandBuffer, stagingBuffer->buffer, texture);
    } else {
        copyBufferToTexture(commandBuffer, stagingBuffer->buffer, texture, stagingBuffer->copyRegions);
    }
    textureLayoutTransition.transition(commandBuffer, texture, transferGate, shaderReadOnlyGate);
}