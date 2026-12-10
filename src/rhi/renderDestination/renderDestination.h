#pragma once

#include <algorithm>
#include <memory>
#include <vector>

#include "device.h"
#include "logger.h"
#include "swapchain.h"
#include "texture.h"
#include "vulkanCommon.h"

namespace vax::rhi {

class RenderDestination final {
  public:
    friend class RenderDestinationBuilder;

    struct ColorAttachment final {
        VkFormat format;
        std::unique_ptr<Texture> texture = nullptr;
        VkRenderingAttachmentInfo renderingAttachmentInfo = {};
    };

    struct SwapchainAttachment final {
        Swapchain* swapchain;
        std::vector<VkRenderingAttachmentInfo> renderingAttachmentInfos;
    };

    explicit RenderDestination(const Device& device) noexcept
        : _device(device) {}

    ~RenderDestination() = default;

    RenderDestination(const RenderDestination& other) = delete;
    RenderDestination& operator=(const RenderDestination& other) = delete;
    RenderDestination(RenderDestination&& other) noexcept = delete;
    RenderDestination& operator=(RenderDestination&& other) noexcept = delete;

    std::vector<VkRenderingAttachmentInfo> colorRenderingAttachmentInfos(uint32_t imageIndex) const noexcept {
        std::vector<VkRenderingAttachmentInfo> result;
        for (const auto& [name, renderingAttachmentInfos] : _colorRenderingAttachmentInfos) {
            if (renderingAttachmentInfos.empty()) [[unlikely]] {
                continue;
            }
            auto readIndex = renderingAttachmentInfos.size() - 1 < imageIndex ? 0 : imageIndex;
            result.push_back(renderingAttachmentInfos[readIndex]);
        }
        return result;
    }

    std::optional<VkRenderingAttachmentInfo> depthRenderingAttachmentInfo(uint32_t imageIndex) const noexcept {
        if (_depthRenderingAttachmentInfos.empty()) {
            return std::nullopt;
        }
        auto readIndex = _depthRenderingAttachmentInfos.size() - 1 < imageIndex ? 0 : imageIndex;
        return _depthRenderingAttachmentInfos[readIndex];
    }

    const std::vector<Texture*> getColorTextures(const std::string& name) const noexcept {
        auto it = _colorTextures.find(name);
        if (it == _colorTextures.end()) {
            return {};
        }
        std::vector<Texture*> textures;
        textures.reserve(it->second.size());
        for (const auto& texture : it->second) {
            textures.push_back(texture.get());
        }
        return textures;
    }

    const std::vector<Texture*> getDepthTextures() const noexcept {
        std::vector<Texture*> textures;
        textures.reserve(_depthTextures.size());
        for (const auto& texture : _depthTextures) {
            textures.push_back(texture.get());
        }
        return textures;
    }

    std::vector<VkFormat> getColorFormats() const noexcept {
        std::vector<VkFormat> formats;
        formats.reserve(_colorFormats.size());
        for (const auto& [name, format] : _colorFormats) {
            formats.push_back(format);
        }
        if (_swapchainAttachment) {
            formats.push_back(_swapchainAttachment->swapchain->swapchainImageFormat);
        }
        return formats;
    }

    VkFormat getDepthFormat() const noexcept {
        if (!_depthFormat) {
            return VK_FORMAT_UNDEFINED;
        }
        return *_depthFormat;
    }

    std::optional<SwapchainAttachment> getSwapchainAttachment() const noexcept { return _swapchainAttachment; }

    uint32_t getNumberOfColorAttachments() const noexcept { return _numberOfColorAttachments; }

  private:
    dev::Logger _logger = dev::Logger("RenderDestination");

    std::reference_wrapper<const Device> _device;

    uint32_t _numberOfColorAttachments = 0;

    std::optional<SwapchainAttachment> _swapchainAttachment;

    std::unordered_map<std::string, std::vector<std::unique_ptr<Texture>>> _colorTextures;
    std::unordered_map<std::string, VkFormat> _colorFormats;
    std::unordered_map<std::string, std::vector<VkRenderingAttachmentInfo>> _colorRenderingAttachmentInfos;

    std::vector<std::unique_ptr<Texture>> _depthTextures;
    std::optional<VkFormat> _depthFormat;
    std::vector<std::optional<VkRenderingAttachmentInfo>> _depthRenderingAttachmentInfos;

    bool _fill(
        std::optional<SwapchainAttachment> swapchainAttachment,
        std::unordered_map<std::string, std::vector<ColorAttachment>> colorAttachments,
        std::vector<ColorAttachment> depthAttachments
    ) noexcept {
        _swapchainAttachment = swapchainAttachment;
        _numberOfColorAttachments = colorAttachments.size();
        if (_swapchainAttachment) {
            _numberOfColorAttachments += 1;
        }
        for (auto& [name, colorAttachments] : colorAttachments) {
            for (uint32_t i = 0; i < colorAttachments.size(); ++i) {
                auto& currentColorAttachment = colorAttachments[i];
                _colorTextures[name].push_back(std::move(currentColorAttachment.texture));
                _colorRenderingAttachmentInfos[name].push_back(currentColorAttachment.renderingAttachmentInfo);
                _colorFormats[name] = currentColorAttachment.format;
            }
        }

        for (auto& depthAttachment : depthAttachments) {
            _depthTextures.push_back(std::move(depthAttachment.texture));
            _depthRenderingAttachmentInfos.push_back(depthAttachment.renderingAttachmentInfo);
            _depthFormat = depthAttachment.format;
        }
        return true;
    }
};

} // namespace vax::rhi