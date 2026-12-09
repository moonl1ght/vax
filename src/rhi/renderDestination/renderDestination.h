#pragma once

#include <memory>
#include <vector>

#include "device.h"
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

    explicit RenderDestination(const Device& device) noexcept
        : _device(device) {}

    ~RenderDestination() = default;

    RenderDestination(const RenderDestination& other) = delete;
    RenderDestination& operator=(const RenderDestination& other) = delete;
    RenderDestination(RenderDestination&& other) noexcept = delete;
    RenderDestination& operator=(RenderDestination&& other) noexcept = delete;

    std::span<const VkRenderingAttachmentInfo> colorRenderingAttachmentInfos(uint32_t imageIndex) const noexcept {
        if (imageIndex >= _colorRenderingAttachmentInfos.size()) {
            return std::span<const VkRenderingAttachmentInfo>();
        }
        return _colorRenderingAttachmentInfos[imageIndex];
    }

    std::optional<VkRenderingAttachmentInfo> depthRenderingAttachmentInfo(uint32_t imageIndex = 0) const noexcept {
        if (imageIndex >= _depthRenderingAttachmentInfos.size()) {
            return std::nullopt;
        }
        return _depthRenderingAttachmentInfos[imageIndex];
    }

    const std::vector<std::unique_ptr<Texture>>* getColorTextures(const std::string& name) const noexcept {
        auto it = _colorTextures.find(name);
        if (it == _colorTextures.end()) {
            return nullptr;
        }
        return &it->second;
    }

    const std::vector<std::unique_ptr<Texture>>* getDepthTextures() const noexcept { return &_depthTextures; }

    VkFormat getColorFormat(const std::string& name) const noexcept {
        auto it = _colorFormats.find(name);
        if (it == _colorFormats.end()) {
            return VK_FORMAT_UNDEFINED;
        }
        return it->second;
    }

    std::vector<VkFormat> getColorFormats() const noexcept {
        std::vector<VkFormat> formats;
        formats.reserve(_colorFormats.size());
        for (const auto& [name, format] : _colorFormats) {
            formats.push_back(format);
        }
        return formats;
    }

    VkFormat getDepthFormat() const noexcept {
        if (!_depthFormat) {
            return VK_FORMAT_UNDEFINED;
        }
        return *_depthFormat;
    }

  private:
    std::reference_wrapper<const Device> _device;

    std::unordered_map<std::string, std::vector<std::unique_ptr<Texture>>> _colorTextures;
    std::unordered_map<std::string, VkFormat> _colorFormats;
    std::vector<std::vector<VkRenderingAttachmentInfo>> _colorRenderingAttachmentInfos;

    std::vector<std::unique_ptr<Texture>> _depthTextures;
    std::optional<VkFormat> _depthFormat;
    std::vector<std::optional<VkRenderingAttachmentInfo>> _depthRenderingAttachmentInfos;

    bool _fill(
        uint32_t numberOfFrames,
        std::unordered_map<std::string, std::vector<ColorAttachment>> colorAttachments,
        std::vector<ColorAttachment> depthAttachments
    ) noexcept {
        _colorRenderingAttachmentInfos.assign(numberOfFrames, std::vector<VkRenderingAttachmentInfo>());
        for (auto& [name, colorAttachments] : colorAttachments) {
            if (colorAttachments.size() != numberOfFrames) {
                return false;
            }
            for (uint32_t i = 0; i < colorAttachments.size(); ++i) {
                auto& currentColorAttachment = colorAttachments[i];
                _colorRenderingAttachmentInfos[i].push_back(currentColorAttachment.renderingAttachmentInfo);
                _colorTextures[name].push_back(std::move(currentColorAttachment.texture));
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