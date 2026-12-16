#pragma once

#include <nlohmann/json.hpp>
#include <optional>
#include <string>
#include <unordered_map>

#include "attachmentConfig.h"
#include "colorBlendStateConfig.h"
#include "jsonOptional.h"
#include "renderDestinationConfig.h"
#include "shaderModuleConfig.h"

namespace vax::rhi {

struct DepthStencilState final {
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

struct PipelineConfig final {
    enum class Type {
        GRAPHICS,
        COMPUTE,
    };

    Type type = Type::GRAPHICS;
    ShaderModuleConfig shaderModuleConfig;
    std::optional<DepthStencilState> depthStencilState;
    std::optional<std::string> renderDestinationName;
};

struct Pipelines final {
    std::unordered_map<std::string, PipelineConfig> pipelines;
    std::unordered_map<std::string, RenderDestinationConfig> renderDestinations;
    std::unordered_map<std::string, ColorBlendStateConfig> colorBlendStates;
    AttachmentConfig attachments;
};

NLOHMANN_JSON_SERIALIZE_ENUM(
    DepthStencilState::DepthCompareOp::Type,
    {
    {DepthStencilState::DepthCompareOp::Type::greater, "greater"},
    {DepthStencilState::DepthCompareOp::Type::never, "never"},
    {DepthStencilState::DepthCompareOp::Type::less, "less"},
    {DepthStencilState::DepthCompareOp::Type::equal, "equal"},
    {DepthStencilState::DepthCompareOp::Type::lessOrEqual, "lessOrEqual"},
    {DepthStencilState::DepthCompareOp::Type::greaterOrEqual, "greaterOrEqual"},
    {DepthStencilState::DepthCompareOp::Type::notEqual, "notEqual"},
    {DepthStencilState::DepthCompareOp::Type::always, "always"},
    }
)

inline void to_json(nlohmann::json& j, const DepthStencilState::DepthCompareOp& op) { j = op.type; }

inline void from_json(const nlohmann::json& j, DepthStencilState::DepthCompareOp& op) { j.get_to(op.type); }

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(
    DepthStencilState, depthTestEnable, depthWriteEnable, depthCompareOp, depthBoundsTestEnable, stencilTestEnable
)

NLOHMANN_JSON_SERIALIZE_ENUM(
    PipelineConfig::Type,
    {
    {PipelineConfig::Type::GRAPHICS, "graphics"},
    {PipelineConfig::Type::COMPUTE, "compute"},
    }
)

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(
    PipelineConfig, type, shaderModuleConfig, depthStencilState, renderDestinationName
)

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(Pipelines, pipelines, renderDestinations, colorBlendStates, attachments)

} // namespace vax::rhi