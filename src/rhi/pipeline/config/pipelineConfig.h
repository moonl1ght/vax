#pragma once

#include <nlohmann/json.hpp>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "jsonOptional.h"
#include "renderDestinationConfig.h"
#include "shaderModuleConfig.h"

namespace vax::rhi {

struct DepthStencilStateV2 final {
    struct DepthCompareOp final {
        enum class Type {
            never,
            less,
            equal,
            lessOrEqual,
            greater,
            greaterOrEqual,
            notEqual,
            always,
        };

        Type type = Type::greater;

        VkCompareOp vkCompareOp() const noexcept {
            switch (type) {
            case Type::never:
                return VK_COMPARE_OP_NEVER;
            case Type::less:
                return VK_COMPARE_OP_LESS;
            case Type::equal:
                return VK_COMPARE_OP_EQUAL;
            case Type::lessOrEqual:
                return VK_COMPARE_OP_LESS_OR_EQUAL;
            case Type::greater:
                return VK_COMPARE_OP_GREATER;
            case Type::greaterOrEqual:
                return VK_COMPARE_OP_GREATER_OR_EQUAL;
            case Type::notEqual:
                return VK_COMPARE_OP_NOT_EQUAL;
            case Type::always:
                return VK_COMPARE_OP_ALWAYS;
            default:
                return VK_COMPARE_OP_GREATER;
            }
        };
    };

    bool depthTestEnable = true;
    bool depthWriteEnable = true;
    DepthCompareOp depthCompareOp = {};
    bool depthBoundsTestEnable = false;
    bool stencilTestEnable = false;
};

struct DepthStencilState final {
    bool depthTestEnable = true;
    bool depthWriteEnable = true;
    VkCompareOp depthCompareOp = VK_COMPARE_OP_GREATER;
    bool depthBoundsTestEnable = false;
    bool stencilTestEnable = false;
};

struct PipelineConfig final {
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
    ShaderModuleConfig shaderModuleConfig;
    DepthStencilState depthStencilState = {};
    std::optional<AttachmentFormats> attachmentFormats = std::nullopt;
};

struct PipelineConfigV2 final {
    enum class Type {
        GRAPHICS,
        COMPUTE,
    };

    Type type = Type::GRAPHICS;
    std::string name;
    ShaderModuleConfig shaderModuleConfig;
    std::optional<DepthStencilStateV2> depthStencilState;
    std::optional<std::string> renderDestinationName;
};

struct Pipelines final {
    std::vector<PipelineConfigV2> pipelines;
    std::unordered_map<std::string, RenderDestinationConfig> renderDestinations;
};

NLOHMANN_JSON_SERIALIZE_ENUM(
    DepthStencilStateV2::DepthCompareOp::Type,
    {
    {DepthStencilStateV2::DepthCompareOp::Type::greater, "greater"},
    {DepthStencilStateV2::DepthCompareOp::Type::never, "never"},
    {DepthStencilStateV2::DepthCompareOp::Type::less, "less"},
    {DepthStencilStateV2::DepthCompareOp::Type::equal, "equal"},
    {DepthStencilStateV2::DepthCompareOp::Type::lessOrEqual, "lessOrEqual"},
    {DepthStencilStateV2::DepthCompareOp::Type::greaterOrEqual, "greaterOrEqual"},
    {DepthStencilStateV2::DepthCompareOp::Type::notEqual, "notEqual"},
    {DepthStencilStateV2::DepthCompareOp::Type::always, "always"},
    }
)

inline void to_json(nlohmann::json& j, const DepthStencilStateV2::DepthCompareOp& op) { j = op.type; }

inline void from_json(const nlohmann::json& j, DepthStencilStateV2::DepthCompareOp& op) { j.get_to(op.type); }

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(
    DepthStencilStateV2, depthTestEnable, depthWriteEnable, depthCompareOp, depthBoundsTestEnable, stencilTestEnable
)

NLOHMANN_JSON_SERIALIZE_ENUM(
    PipelineConfigV2::Type,
    {
    {PipelineConfigV2::Type::GRAPHICS, "graphics"},
    {PipelineConfigV2::Type::COMPUTE, "compute"},
    }
)

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(
    PipelineConfigV2, type, name, shaderModuleConfig, depthStencilState, renderDestinationName
)

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Pipelines, pipelines, renderDestinations)

constexpr std::unordered_map<std::string, PipelineConfig> defaultPipelines() {
    return {
        {
        "jfa_init",
        PipelineConfig{
        PipelineConfig::Type::COMPUTE, "jfa_init", ShaderModuleConfig::Compute("compute/jfa", "jfa_init")
        },
        },
        {
        "jfa_step",
        PipelineConfig{
        PipelineConfig::Type::COMPUTE, "jfa_step", ShaderModuleConfig::Compute("compute/jfa", "jfa_step")
        },
        },
        {
        "finalblend",
        PipelineConfig{
        PipelineConfig::Type::GRAPHICS,
        "finalblend",
        ShaderModuleConfig::GraphicsVF("finalblend"),
        DepthStencilState{
        .depthWriteEnable = false,
        .depthCompareOp = VK_COMPARE_OP_GREATER_OR_EQUAL,
        }
        },
        },
        {
        "finalblend_cam",
        PipelineConfig{
        PipelineConfig::Type::GRAPHICS,
        "finalblend_cam",
        ShaderModuleConfig::GraphicsVF("finalblend", "vertex_main", "fragment_cam_main"),
        DepthStencilState{
        .depthWriteEnable = false,
        .depthCompareOp = VK_COMPARE_OP_GREATER_OR_EQUAL,
        }
        },
        },
        {
        "pbr",
        PipelineConfig{PipelineConfig::Type::GRAPHICS, "pbr", ShaderModuleConfig::GraphicsVF("fragments/pbr/pbr")},
        },
        {
        "shadow",
        PipelineConfig{
        PipelineConfig::Type::GRAPHICS, "shadow", ShaderModuleConfig::GraphicsV("base", "base_vertex_main")
        },
        },
        {
        "simple",
        PipelineConfig{PipelineConfig::Type::GRAPHICS, "simple", ShaderModuleConfig::GraphicsVF("fragments/simple")},
        },
    };
}
} // namespace vax::rhi