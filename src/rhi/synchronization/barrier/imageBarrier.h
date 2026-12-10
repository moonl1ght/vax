#pragma once

#include "vulkanCommon.h"

namespace vax::rhi {

struct ImageBarrier final {
  public:
    struct Gate final {
        static Gate globalUndefined() {
            return {
                .stageMask = VK_PIPELINE_STAGE_2_ALL_COMMANDS_BIT,
                .accessMask = VK_ACCESS_2_MEMORY_WRITE_BIT | VK_ACCESS_2_MEMORY_READ_BIT,
                .layout = VK_IMAGE_LAYOUT_UNDEFINED,
            };
        }

        static Gate globalTransfer() {
            return {
                .stageMask = VK_PIPELINE_STAGE_2_TRANSFER_BIT,
                .accessMask = VK_ACCESS_2_TRANSFER_WRITE_BIT,
                .layout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
            };
        }

        static Gate globalShaderReadOnly() {
            return {
                .stageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
                .accessMask = VK_ACCESS_2_SHADER_READ_BIT,
                .layout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
            };
        }

        static Gate colorAttachmentWrite() {
            return {
                .stageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                .accessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT,
                .layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
            };
        }

        static Gate colorAttachmentReadWrite() {
            return {
                .stageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                .accessMask = VK_ACCESS_2_COLOR_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT,
                .layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
            };
        }

        static Gate colorAttachmentRead() {
            return {
                .stageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                .accessMask = VK_ACCESS_2_COLOR_ATTACHMENT_READ_BIT,
                .layout = VK_IMAGE_LAYOUT_COLOR_ATTACHMENT_OPTIMAL,
            };
        }

        static Gate colorAttachmentDontCare() {
            return {
                .stageMask = VK_PIPELINE_STAGE_2_COLOR_ATTACHMENT_OUTPUT_BIT,
                .accessMask = VK_ACCESS_2_NONE,
                .layout = VK_IMAGE_LAYOUT_UNDEFINED,
            };
        }

        static Gate depthAttachmentWrite() {
            return {
                .stageMask = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                .accessMask = VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT,
                .layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
            };
        }

        static Gate depthAttachmentReadWrite() {
            return {
                .stageMask = VK_PIPELINE_STAGE_2_EARLY_FRAGMENT_TESTS_BIT | VK_PIPELINE_STAGE_2_LATE_FRAGMENT_TESTS_BIT,
                .accessMask =
                    VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_WRITE_BIT | VK_ACCESS_2_DEPTH_STENCIL_ATTACHMENT_READ_BIT,
                .layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_ATTACHMENT_OPTIMAL,
            };
        }

        static Gate fragmentShaderReadOnly() {
            return {
                .stageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
                .accessMask = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT,
                .layout = VK_IMAGE_LAYOUT_SHADER_READ_ONLY_OPTIMAL,
            };
        }

        static Gate fragmentShaderDontCare() {
            return {
                .stageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
                .accessMask = VK_ACCESS_2_NONE,
                .layout = VK_IMAGE_LAYOUT_UNDEFINED,
            };
        }

        static Gate depthFragmentShaderReadOnly() {
            return {
                .stageMask = VK_PIPELINE_STAGE_2_FRAGMENT_SHADER_BIT,
                .accessMask = VK_ACCESS_2_SHADER_SAMPLED_READ_BIT,
                .layout = VK_IMAGE_LAYOUT_DEPTH_STENCIL_READ_ONLY_OPTIMAL,
            };
        }

        static Gate presentSrcKHR() {
            return {
                .stageMask = VK_PIPELINE_STAGE_2_NONE,
                .accessMask = VK_ACCESS_2_NONE,
                .layout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
            };
        }

        VkPipelineStageFlags2 stageMask;
        VkAccessFlags2 accessMask;
        VkImageLayout layout;
    };

    struct SubresourceRange final {
        VkImageAspectFlags aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        uint32_t baseMipLevel = 0;
        uint32_t levelCount = 1;
        uint32_t baseArrayLayer = 0;
        uint32_t layerCount = 1;
    };

    explicit ImageBarrier(Gate source, Gate destination, VkImage image, SubresourceRange subresourceRange) noexcept {
        VkImageMemoryBarrier2 barrier{
            .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER_2,
            .pNext = nullptr,
            .srcStageMask = source.stageMask,
            .srcAccessMask = source.accessMask,
            .dstStageMask = destination.stageMask,
            .dstAccessMask = destination.accessMask,
            .oldLayout = source.layout,
            .newLayout = destination.layout,
            .image = image,
            .subresourceRange = {
            .aspectMask = subresourceRange.aspectMask,
            .baseMipLevel = subresourceRange.baseMipLevel,
            .levelCount = subresourceRange.levelCount,
            .baseArrayLayer = subresourceRange.baseArrayLayer,
            .layerCount = subresourceRange.layerCount,
            },
        };
        _barrier = barrier;
    }

    ~ImageBarrier() noexcept = default;

    VkImageMemoryBarrier2 vkImageMemoryBarrier() const noexcept { return _barrier; }

  private:
    VkImageMemoryBarrier2 _barrier{};
};

} // namespace vax::rhi