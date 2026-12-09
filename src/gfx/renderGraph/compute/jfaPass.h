#pragma once

#include "passNode.h"
#include "pipelineManager.h"
#include "renderDestination.h"
#include "texture.h"

namespace vax::gfx {

class JFAPass final : public PassNode {
  public:
    JFAPass(std::string_view id, const rhi::Device& device, rhi::PipelineManager& pipelineManager) noexcept
        : PassNode(id)
        , _device(device)
        , _pipelineManager(pipelineManager) {
        _textureFactory = std::make_unique<rhi::TextureFactory>(device, pipelineManager.descriptorRegistry());
    };

    ~JFAPass() = default;

    JFAPass(const JFAPass& other) = delete;
    JFAPass& operator=(const JFAPass& other) = delete;
    JFAPass(JFAPass&& other) noexcept = default;
    JFAPass& operator=(JFAPass&& other) noexcept = default;

    void setup(rhi::RenderDestination* inputRenderDestination);

    void update(rhi::RenderDestination* inputRenderDestination);

    SampledImageShaderHandle outputImage(RunPassInfo& runPassInfo) const {
        if (_isFinalImageA) {
            return _jfaTexturesA[runPassInfo.frameIndex]->sampledShaderHandle();
        } else {
            return _jfaTexturesB[runPassInfo.frameIndex]->sampledShaderHandle();
        }
    }

    void runPass(RunPassInfo& runPassInfo) override;

  private:
    dev::Logger _logger = dev::Logger("JFAPass");
    std::reference_wrapper<const rhi::Device> _device;
    std::reference_wrapper<const rhi::PipelineManager> _pipelineManager;
    std::unique_ptr<rhi::TextureFactory> _textureFactory;

    std::optional<rhi::Pipeline> _initPipeline;
    std::optional<rhi::Pipeline> _stepPipeline;

    const std::vector<std::unique_ptr<rhi::Texture>>* _inputMaskTextures;
    const std::vector<std::unique_ptr<rhi::Texture>>* _inputDepthTextures;
    std::vector<std::unique_ptr<rhi::Texture>> _jfaTexturesA;
    std::vector<std::unique_ptr<rhi::Texture>> _jfaTexturesB;
    rhi::RenderDestination* _inputRenderDestination;
    bool _isFinalImageA = true;

    void _createTextures(
        const std::vector<std::unique_ptr<rhi::Texture>>& maskTextures,
        const std::unique_ptr<rhi::Texture>& depthTexture
    );
};

} // namespace vax::gfx