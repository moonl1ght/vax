#pragma once

#include <optional>
#include <string>
#include <vector>
#include <vulkan/vulkan_core.h>

#include "device.h"
#include "pipelineConfig.h"
#include "renderDestinationConfig.h"
#include "shaderModule.h"

namespace vax::rhi {

// MARK: - ComputePipelineBuilder

class PipelineLayoutBuilder final {
  public:
    explicit PipelineLayoutBuilder(const vax::rhi::Device& device, uint32_t pushConstantSize = 128) noexcept
        : _device(device)
        , _pushConstantSize(pushConstantSize) {};

    ~PipelineLayoutBuilder() = default;

    VkPipelineLayout build(std::string name) const noexcept;

    void addDescriptorSetLayout(VkDescriptorSetLayout descriptorSetLayout) noexcept {
        _descriptorSetLayouts.push_back(descriptorSetLayout);
    }

  private:
    dev::Logger _logger = dev::Logger("PipelineLayoutBuilder");
    const uint32_t _pushConstantSize;
    std::reference_wrapper<const vax::rhi::Device> _device;
    std::vector<VkDescriptorSetLayout> _descriptorSetLayouts;
};

class ComputePipelineBuilder final {
  public:
    explicit ComputePipelineBuilder(const vax::rhi::Device& device) noexcept
        : _device(device) {};

    ~ComputePipelineBuilder() = default;

    std::optional<VkPipeline> build(std::string name) noexcept;

    void setPipelineLayout(const VkPipelineLayout& pipelineLayout) noexcept { _pipelineLayout = pipelineLayout; }

    void setShaderModule(const ShaderModule& module, const char* name) noexcept;

  private:
    dev::Logger _logger = dev::Logger("ComputePipelineBuilder");
    std::reference_wrapper<const vax::rhi::Device> _device;
    VkPipelineLayout _pipelineLayout = VK_NULL_HANDLE;
    VkPipelineShaderStageCreateInfo _shaderStageInfo = {};
};

// MARK: - GraphicsPipelineBuilder

class GraphicsPipelineBuilder final {
  public:
    explicit GraphicsPipelineBuilder(const vax::rhi::Device& device, const vax::rhi::Pipelines& pipelines) noexcept
        : _device(device)
        , _pipelines(pipelines) {};

    std::optional<VkPipeline> build(std::string name, VkPipelineLayout pipelineLayout) noexcept;

    void addShaderStage(VkShaderStageFlagBits stage, VkShaderModule module, const char* name) noexcept;

    void setInputAssembly(VkPrimitiveTopology topology) noexcept { _topology = topology; }

    void setDepthStencilState(const DepthStencilState& depthStencilState) noexcept {
        _depthStencilState = depthStencilState;
    }

    void setRenderDestinationConfig(const RenderDestinationConfig& renderDestinationConfig) noexcept {
        _renderDestinationConfig = renderDestinationConfig;
    }

  private:
    dev::Logger _logger = dev::Logger("GraphicsPipelineBuilder");

    std::reference_wrapper<const vax::rhi::Device> _device;
    std::reference_wrapper<const vax::rhi::Pipelines> _pipelines;
    std::vector<VkPipelineShaderStageCreateInfo> _shaderStages;
    VkPrimitiveTopology _topology = VK_PRIMITIVE_TOPOLOGY_TRIANGLE_LIST;
    DepthStencilState _depthStencilState = {};
    RenderDestinationConfig _renderDestinationConfig = {};

    std::optional<std::vector<VkPipelineColorBlendAttachmentState>> _buildColorBlendAttachments() const noexcept;
};

} // namespace vax::rhi