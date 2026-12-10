#pragma once

#include "imageBarrier.h"
#include "passNode.h"
#include "renderDestination.h"
#include "texture.h"

namespace vax::gfx {

class BarrierPass final : public PassNode {
  public:
    struct TextureTransition final {
        std::vector<rhi::Texture*> textures;
        rhi::ImageBarrier::Gate sourceGate;
        rhi::ImageBarrier::Gate destinationGate;
        VkImageAspectFlags aspectMask;
    };

    struct SwapchainTransition final {
        std::vector<VkImage>& imageViews;
        rhi::ImageBarrier::Gate sourceGate;
        rhi::ImageBarrier::Gate destinationGate;
    };

    BarrierPass(const std::string& id)
        : PassNode(id) {};

    ~BarrierPass() override = default;

    BarrierPass(const BarrierPass&) = delete;
    BarrierPass(BarrierPass&&) = default;
    BarrierPass& operator=(const BarrierPass&) = delete;
    BarrierPass& operator=(BarrierPass&&) = default;

    void addTextureTransition(TextureTransition textureTransition) noexcept {
        _textureTransitions.push_back(textureTransition);
    }

    void addSwapchainTransition(SwapchainTransition swapchainTransition) noexcept {
        _swapchainTransitions.push_back(swapchainTransition);
    }

    void runPass(const RunPassContext& context) override;

  private:
    std::vector<TextureTransition> _textureTransitions;
    std::vector<SwapchainTransition> _swapchainTransitions;
};

} // namespace vax::gfx