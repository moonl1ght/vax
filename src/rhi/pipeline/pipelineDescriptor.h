#pragma once

#include "shaderModuleDescriptor.h"
#include <optional>
#include <string>

namespace vax::rhi {

struct DepthStencilState {
    bool depthTestEnable = true;
    bool depthWriteEnable = true;
    VkCompareOp depthCompareOp = VK_COMPARE_OP_GREATER;
    bool depthBoundsTestEnable = false;
    bool stencilTestEnable = false;
};

struct PipelineDescriptor final {
    struct AttachmentFormats final {
        std::vector<VkFormat> colorFormats;
        VkFormat depthFormat = VK_FORMAT_UNDEFINED;
    };

    enum class Type {
        GRAPHICS,
        COMPUTE,
    };

    Type type;
    std::string name;
    ShaderModuleDescriptor shaderModuleDescriptor;
    DepthStencilState depthStencilState = {};
    std::optional<AttachmentFormats> attachmentFormats = std::nullopt;
};

constexpr std::unordered_map<std::string, PipelineDescriptor> defaultPipelines() {
    return {
        {
        "jfa_init",
        PipelineDescriptor{
        PipelineDescriptor::Type::COMPUTE, "jfa_init", ShaderModuleDescriptor::Compute("compute/jfa", "jfa_init")
        },
        },
        {
        "jfa_step",
        PipelineDescriptor{
        PipelineDescriptor::Type::COMPUTE, "jfa_step", ShaderModuleDescriptor::Compute("compute/jfa", "jfa_step")
        },
        },
        {
        "finalblend",
        PipelineDescriptor{
        PipelineDescriptor::Type::GRAPHICS,
        "finalblend",
        ShaderModuleDescriptor::GraphicsVF("finalblend"),
        DepthStencilState{
        .depthWriteEnable = false,
        .depthCompareOp = VK_COMPARE_OP_GREATER_OR_EQUAL,
        }
        },
        },
        {
        "finalblend_cam",
        PipelineDescriptor{
        PipelineDescriptor::Type::GRAPHICS,
        "finalblend_cam",
        ShaderModuleDescriptor::GraphicsVF("finalblend", "vertex_main", "fragment_cam_main"),
        DepthStencilState{
        .depthWriteEnable = false,
        .depthCompareOp = VK_COMPARE_OP_GREATER_OR_EQUAL,
        }
        },
        },
        {
        "pbr",
        PipelineDescriptor{
        PipelineDescriptor::Type::GRAPHICS, "pbr", ShaderModuleDescriptor::GraphicsVF("fragments/pbr/pbr")
        },
        },
        {
        "shadow",
        PipelineDescriptor{
        PipelineDescriptor::Type::GRAPHICS, "shadow", ShaderModuleDescriptor::GraphicsV("base", "base_vertex_main")
        },
        },
        {
        "simple",
        PipelineDescriptor{
        PipelineDescriptor::Type::GRAPHICS, "simple", ShaderModuleDescriptor::GraphicsVF("fragments/simple")
        },
        },
    };
}
} // namespace vax::rhi