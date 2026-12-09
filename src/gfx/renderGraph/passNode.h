#pragma once

#include "commandBuffer.h"
#include "sceneDrawData.h"
#include "shaderResourceHandle.h"
#include <string>

namespace vax::gfx {

class PassNode {
  public:
    struct FrameTextureHandles final {
        SampledImageShaderHandle mainColor;
        SampledImageShaderHandle mainMask;
        SampledImageShaderHandle mainDepth;
        SampledImageShaderHandle agentCameraColor;
    };

    struct RunPassInfo final {
        vax::rhi::CommandBuffer& commandBuffer;
        std::vector<uint32_t> imageIndices;
        uint32_t frameIndex;
        FrameTextureHandles frameTextures{};
        std::optional<SceneDrawData> sceneDrawData;
    };

    PassNode* prev = nullptr;
    std::unique_ptr<PassNode> next = nullptr;

    PassNode(std::string_view id)
        : _id(id) {};

    PassNode(const PassNode&) = delete;
    PassNode(PassNode&&) = default;
    PassNode& operator=(const PassNode&) = delete;
    PassNode& operator=(PassNode&&) = default;

    virtual ~PassNode() = default;

    virtual void execute(RunPassInfo& runPassInfo) final {
        if (isEnabled()) {
            runPass(runPassInfo);
        }
        if (next) {
            next->execute(runPassInfo);
        }
    }

    void setEnabled(bool enabled) { _enabled = enabled; }

    bool isEnabled() const { return _enabled; }

    virtual void runPass(RunPassInfo& runPassInfo) = 0;

    std::string id() const { return _id; }

  protected:
    std::string _id;
    bool _enabled = true;
};

} // namespace vax::gfx