#include <algorithm>

#include "pipelineBuilder.h"

using namespace vax::rhi;

VkPipelineLayout PipelineLayoutBuilder::build(std::string name) const noexcept {
    VkPushConstantRange pushConstantRange{
        .stageFlags = VK_SHADER_STAGE_ALL,
        .offset = 0,
        .size = _pushConstantSize,
    };
    VkPipelineLayoutCreateInfo pipelineLayoutInfo{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO,
        .setLayoutCount = static_cast<uint32_t>(_descriptorSetLayouts.size()),
        .pSetLayouts = _descriptorSetLayouts.data(),
        .pushConstantRangeCount = 1,
        .pPushConstantRanges = &pushConstantRange,
    };
    VkPipelineLayout pipelineLayout;
    auto result = vkCreatePipelineLayout(_device.get().vkDevice(), &pipelineLayoutInfo, nullptr, &pipelineLayout);
    if (result != VK_SUCCESS) {
        _logger.error("failed to create pipeline layout!");
        return VK_NULL_HANDLE;
    }

    VkDebugUtilsObjectNameInfoEXT nameInfo{
        .sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_OBJECT_NAME_INFO_EXT,
        .objectType = VK_OBJECT_TYPE_PIPELINE_LAYOUT,
        .objectHandle = reinterpret_cast<size_t>(pipelineLayout),
        .pObjectName = (name + "_pipeline_layout").c_str(),
    };
    vax::rhi::pfnSetDebugUtilsObjectNameEXT(_device.get().vkDevice(), &nameInfo);
    return pipelineLayout;
}

// MARK: - ComputePipelineBuilder

std::optional<VkPipeline> ComputePipelineBuilder::build(std::string name) noexcept {
    if (_shaderStageInfo.stage != VK_SHADER_STAGE_COMPUTE_BIT) {
        _logger.error("Compute pipeline requires compute shader stage!");
        return std::nullopt;
    }

    VkComputePipelineCreateInfo computePipelineCreateInfo{
        .sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO,
        .pNext = nullptr,
        .stage = _shaderStageInfo,
        .layout = _pipelineLayout,
    };

    VkPipeline pipeline;
    auto result = vkCreateComputePipelines(
        _device.get().vkDevice(), VK_NULL_HANDLE, 1, &computePipelineCreateInfo, nullptr, &pipeline
    );
    if (!VK_CHECK(result)) {
        _logger.error("Failed to create compute pipeline!");
        return std::nullopt;
    }

    return pipeline;
}

void ComputePipelineBuilder::setShaderModule(const ShaderModule& module, const char* name) noexcept {
    VkPipelineShaderStageCreateInfo shaderStageInfo{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
        .stage = VK_SHADER_STAGE_COMPUTE_BIT,
        .module = module.vkModule,
        .pName = name,
    };
    _shaderStageInfo = shaderStageInfo;
}

// MARK: - GraphicsPipelineBuilder

std::optional<VkPipeline> GraphicsPipelineBuilder::build(std::string name, VkPipelineLayout pipelineLayout) noexcept {
    VkPipelineInputAssemblyStateCreateInfo inputAssembly{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_INPUT_ASSEMBLY_STATE_CREATE_INFO,
        .topology = _topology,
        .primitiveRestartEnable = VK_FALSE,
    };
    VkPipelineViewportStateCreateInfo viewportState{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_VIEWPORT_STATE_CREATE_INFO,
        .viewportCount = 1,
        .scissorCount = 1,
    };
    VkPipelineRasterizationStateCreateInfo rasterizer{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_RASTERIZATION_STATE_CREATE_INFO,
        .depthClampEnable = VK_FALSE,
        .rasterizerDiscardEnable = VK_FALSE,
        .polygonMode = VK_POLYGON_MODE_FILL,
        .cullMode = VK_CULL_MODE_BACK_BIT,
        .frontFace = VK_FRONT_FACE_COUNTER_CLOCKWISE,
        .depthBiasEnable = VK_FALSE,
    };
    VkPipelineMultisampleStateCreateInfo multisampling{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_MULTISAMPLE_STATE_CREATE_INFO,
        .rasterizationSamples = VK_SAMPLE_COUNT_1_BIT,
        .sampleShadingEnable = VK_FALSE,
    };
    VkPipelineDepthStencilStateCreateInfo depthStencil{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_DEPTH_STENCIL_STATE_CREATE_INFO,
        .depthTestEnable = _depthStencilState.depthTestEnable,
        .depthWriteEnable = _depthStencilState.depthWriteEnable,
        .depthCompareOp = _depthStencilState.depthCompareOp.vkCompareOp(),
        .depthBoundsTestEnable = _depthStencilState.depthBoundsTestEnable,
        .stencilTestEnable = _depthStencilState.stencilTestEnable,
    };
    std::vector<VkFormat> colorFormats;
    if (auto swapchainAttachment = _renderDestinationConfig.swapchainAttachment) {
        auto it = _pipelines.get().attachments.swapchainAttachments.find(swapchainAttachment->name);
        if (it == _pipelines.get().attachments.swapchainAttachments.end()) {
            _logger.error("Swapchain attachment not found!");
            return std::nullopt;
        }
        colorFormats.push_back(it->second.format.vkFormat());
    }
    for (const auto& colorAttachment : _renderDestinationConfig.attachments) {
        auto it = _pipelines.get().attachments.colorAttachments.find(colorAttachment.name);
        if (it == _pipelines.get().attachments.colorAttachments.end()) {
            _logger.error("Color attachment not found!");
            return std::nullopt;
        }
        colorFormats.push_back(it->second.format.vkFormat());
    }
    VkFormat depthFormat = VK_FORMAT_UNDEFINED;
    if (const auto& depthAttachment = _renderDestinationConfig.depthAttachment) {
        auto it = _pipelines.get().attachments.depthAttachments.find(depthAttachment->name);
        if (it == _pipelines.get().attachments.depthAttachments.end()) {
            _logger.error("Depth attachment not found!");
            return std::nullopt;
        }
        depthFormat = it->second.format.vkFormat();
    }
    auto colorBlendAttachments = _buildColorBlendAttachments();
    if (!colorBlendAttachments) {
        _logger.error("Invalid color blend states for pipeline: ", name);
        return std::nullopt;
    }

    VkPipelineColorBlendStateCreateInfo colorBlending{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_COLOR_BLEND_STATE_CREATE_INFO,
        .logicOpEnable = VK_FALSE,
        .logicOp = VK_LOGIC_OP_COPY,
        .attachmentCount = static_cast<uint32_t>(colorBlendAttachments->size()),
        .pAttachments = colorBlendAttachments->data(),
        .blendConstants = {0.0f, 0.0f, 0.0f, 0.0f},
    };
    std::array<VkDynamicState, 2> dynamicStates = {VK_DYNAMIC_STATE_VIEWPORT, VK_DYNAMIC_STATE_SCISSOR};
    VkPipelineDynamicStateCreateInfo dynamicState{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_DYNAMIC_STATE_CREATE_INFO,
        .dynamicStateCount = static_cast<uint32_t>(dynamicStates.size()),
        .pDynamicStates = dynamicStates.data(),
    };
    VkPipelineVertexInputStateCreateInfo vertexInputInfo{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_VERTEX_INPUT_STATE_CREATE_INFO,
        .vertexBindingDescriptionCount = 0,
        .pVertexBindingDescriptions = nullptr,
        .vertexAttributeDescriptionCount = 0,
        .pVertexAttributeDescriptions = nullptr,
    };
    VkPipelineRenderingCreateInfo renderingInfo{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_RENDERING_CREATE_INFO,
        .colorAttachmentCount = static_cast<uint32_t>(colorFormats.size()),
        .pColorAttachmentFormats = colorFormats.data(),
        .depthAttachmentFormat = depthFormat,
    };
    VkGraphicsPipelineCreateInfo pipelineInfo{
        .sType = VK_STRUCTURE_TYPE_GRAPHICS_PIPELINE_CREATE_INFO,
        .pNext = &renderingInfo,
        .stageCount = static_cast<uint32_t>(_shaderStages.size()),
        .pStages = _shaderStages.data(),
        .pVertexInputState = &vertexInputInfo,
        .pInputAssemblyState = &inputAssembly,
        .pViewportState = &viewportState,
        .pRasterizationState = &rasterizer,
        .pMultisampleState = &multisampling,
        .pDepthStencilState = &depthStencil,
        .pColorBlendState = &colorBlending,
        .pDynamicState = &dynamicState,
        .layout = pipelineLayout,
        .renderPass = VK_NULL_HANDLE,
        .subpass = 0,
        .basePipelineHandle = VK_NULL_HANDLE,
    };

    VkPipeline pipeline;
    auto pipelineResult =
        vkCreateGraphicsPipelines(_device.get().vkDevice(), VK_NULL_HANDLE, 1, &pipelineInfo, nullptr, &pipeline);
    if (pipelineResult != VK_SUCCESS) {
        _logger.error("failed to create graphics pipeline!");
        return std::nullopt;
    }

    VkDebugUtilsObjectNameInfoEXT baseGraphicsPipelineNameInfo{
        .sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_OBJECT_NAME_INFO_EXT,
        .objectType = VK_OBJECT_TYPE_PIPELINE,
        .objectHandle = reinterpret_cast<size_t>(pipeline),
        .pObjectName = (name + "_pipeline").c_str(),
    };
    vax::rhi::pfnSetDebugUtilsObjectNameEXT(_device.get().vkDevice(), &baseGraphicsPipelineNameInfo);
    return pipeline;
}

void GraphicsPipelineBuilder::addShaderStage(
    VkShaderStageFlagBits stage, VkShaderModule module, const char* name
) noexcept {
    VkPipelineShaderStageCreateInfo shaderStageInfo{
        .sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO,
        .stage = stage,
        .module = module,
        .pName = name,
    };
    _shaderStages.push_back(shaderStageInfo);
}

std::optional<std::vector<VkPipelineColorBlendAttachmentState>>
GraphicsPipelineBuilder::_buildColorBlendAttachments() const noexcept {
    std::vector<VkPipelineColorBlendAttachmentState> blendAttachments;
    blendAttachments.reserve(_renderDestinationConfig.attachments.size() + 1);
    constexpr VkColorComponentFlags allComponents =
        VK_COLOR_COMPONENT_R_BIT | VK_COLOR_COMPONENT_G_BIT | VK_COLOR_COMPONENT_B_BIT | VK_COLOR_COMPONENT_A_BIT;
    struct ColotBlendAttachment final {
        std::string name;
        VkFormat format;
    };
    std::vector<ColotBlendAttachment> attachments;
    if (const auto& swapchainAttachment = _renderDestinationConfig.swapchainAttachment) {
        auto it = _pipelines.get().attachments.swapchainAttachments.find(swapchainAttachment->name);
        if (it == _pipelines.get().attachments.swapchainAttachments.end()) {
            _logger.error("Swapchain attachment not found!");
            return std::nullopt;
        }
        attachments.push_back(
            {swapchainAttachment->colorBlendStateName.value_or("default"), it->second.format.vkFormat()}
        );
    }
    for (const auto& colorAttachment : _renderDestinationConfig.attachments) {
        auto it = _pipelines.get().attachments.colorAttachments.find(colorAttachment.name);
        if (it == _pipelines.get().attachments.colorAttachments.end()) {
            _logger.error("Color attachment not found!");
            return std::nullopt;
        }
        attachments.push_back({colorAttachment.colorBlendStateName.value_or("default"), it->second.format.vkFormat()});
    }

    for (const auto& attachment : attachments) {
        VkPipelineColorBlendAttachmentState state{
            .blendEnable = VK_FALSE,
            .colorWriteMask = allComponents,
        };
        auto it = _pipelines.get().colorBlendStates.find(attachment.name);
        if (it != _pipelines.get().colorBlendStates.end() && it->second.blendEnable) {
            VkFormatProperties properties;
            vkGetPhysicalDeviceFormatProperties(_device.get().vkPhysicalDevice(), attachment.format, &properties);
            if (!(properties.optimalTilingFeatures & VK_FORMAT_FEATURE_COLOR_ATTACHMENT_BLEND_BIT)) {
                _logger.error("Color attachment '", attachment.name, "' format does not support blending");
                return std::nullopt;
            }
            const auto& blend = it->second;
            state = VkPipelineColorBlendAttachmentState{
                .blendEnable = VK_TRUE,
                .srcColorBlendFactor = blend.srcColorBlendFactor.vkBlendFactor(),
                .dstColorBlendFactor = blend.dstColorBlendFactor.vkBlendFactor(),
                .colorBlendOp = blend.colorBlendOp.vkBlendOp(),
                .srcAlphaBlendFactor = blend.srcAlphaBlendFactor.vkBlendFactor(),
                .dstAlphaBlendFactor = blend.dstAlphaBlendFactor.vkBlendFactor(),
                .alphaBlendOp = blend.alphaBlendOp.vkBlendOp(),
                .colorWriteMask = allComponents,
            };
        }
        blendAttachments.push_back(state);
    }

    return blendAttachments;
}
