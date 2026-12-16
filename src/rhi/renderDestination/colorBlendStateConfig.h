#pragma once

#include <nlohmann/json.hpp>
#include <vulkan/vulkan.h>

namespace vax::rhi {

struct ColorBlendStateConfig final {
    struct BlendFactor final {
        enum class Type {
            zero,
            one,
            srcColor,
            oneMinusSrcColor,
            dstColor,
            oneMinusDstColor,
            srcAlpha,
            oneMinusSrcAlpha,
            dstAlpha,
            oneMinusDstAlpha,
        };

        Type type = Type::one;

        VkBlendFactor vkBlendFactor() const noexcept {
            switch (type) {
            case Type::zero:
                return VK_BLEND_FACTOR_ZERO;
            case Type::one:
                return VK_BLEND_FACTOR_ONE;
            case Type::srcColor:
                return VK_BLEND_FACTOR_SRC_COLOR;
            case Type::oneMinusSrcColor:
                return VK_BLEND_FACTOR_ONE_MINUS_SRC_COLOR;
            case Type::dstColor:
                return VK_BLEND_FACTOR_DST_COLOR;
            case Type::oneMinusDstColor:
                return VK_BLEND_FACTOR_ONE_MINUS_DST_COLOR;
            case Type::srcAlpha:
                return VK_BLEND_FACTOR_SRC_ALPHA;
            case Type::oneMinusSrcAlpha:
                return VK_BLEND_FACTOR_ONE_MINUS_SRC_ALPHA;
            case Type::dstAlpha:
                return VK_BLEND_FACTOR_DST_ALPHA;
            case Type::oneMinusDstAlpha:
                return VK_BLEND_FACTOR_ONE_MINUS_DST_ALPHA;
            default:
                return VK_BLEND_FACTOR_ONE;
            }
        }
    };

    struct BlendOp final {
        enum class Type {
            add,
            subtract,
            reverseSubtract,
            min,
            max,
        };

        Type type = Type::add;

        VkBlendOp vkBlendOp() const noexcept {
            switch (type) {
            case Type::add:
                return VK_BLEND_OP_ADD;
            case Type::subtract:
                return VK_BLEND_OP_SUBTRACT;
            case Type::reverseSubtract:
                return VK_BLEND_OP_REVERSE_SUBTRACT;
            case Type::min:
                return VK_BLEND_OP_MIN;
            case Type::max:
                return VK_BLEND_OP_MAX;
            default:
                return VK_BLEND_OP_ADD;
            }
        }
    };

    bool blendEnable = true;
    BlendFactor srcColorBlendFactor = {BlendFactor::Type::srcAlpha};
    BlendFactor dstColorBlendFactor = {BlendFactor::Type::oneMinusSrcAlpha};
    BlendOp colorBlendOp = {};
    BlendFactor srcAlphaBlendFactor = {BlendFactor::Type::one};
    BlendFactor dstAlphaBlendFactor = {BlendFactor::Type::oneMinusSrcAlpha};
    BlendOp alphaBlendOp = {};
};

NLOHMANN_JSON_SERIALIZE_ENUM(
    ColorBlendStateConfig::BlendFactor::Type,
    {
    {ColorBlendStateConfig::BlendFactor::Type::one, "one"},
    {ColorBlendStateConfig::BlendFactor::Type::zero, "zero"},
    {ColorBlendStateConfig::BlendFactor::Type::srcColor, "srcColor"},
    {ColorBlendStateConfig::BlendFactor::Type::oneMinusSrcColor, "oneMinusSrcColor"},
    {ColorBlendStateConfig::BlendFactor::Type::dstColor, "dstColor"},
    {ColorBlendStateConfig::BlendFactor::Type::oneMinusDstColor, "oneMinusDstColor"},
    {ColorBlendStateConfig::BlendFactor::Type::srcAlpha, "srcAlpha"},
    {ColorBlendStateConfig::BlendFactor::Type::oneMinusSrcAlpha, "oneMinusSrcAlpha"},
    {ColorBlendStateConfig::BlendFactor::Type::dstAlpha, "dstAlpha"},
    {ColorBlendStateConfig::BlendFactor::Type::oneMinusDstAlpha, "oneMinusDstAlpha"},
    }
)

inline void to_json(nlohmann::json& j, const ColorBlendStateConfig::BlendFactor& factor) { j = factor.type; }

inline void from_json(const nlohmann::json& j, ColorBlendStateConfig::BlendFactor& factor) { j.get_to(factor.type); }

NLOHMANN_JSON_SERIALIZE_ENUM(
    ColorBlendStateConfig::BlendOp::Type,
    {
    {ColorBlendStateConfig::BlendOp::Type::add, "add"},
    {ColorBlendStateConfig::BlendOp::Type::subtract, "subtract"},
    {ColorBlendStateConfig::BlendOp::Type::reverseSubtract, "reverseSubtract"},
    {ColorBlendStateConfig::BlendOp::Type::min, "min"},
    {ColorBlendStateConfig::BlendOp::Type::max, "max"},
    }
)

inline void to_json(nlohmann::json& j, const ColorBlendStateConfig::BlendOp& op) { j = op.type; }

inline void from_json(const nlohmann::json& j, ColorBlendStateConfig::BlendOp& op) { j.get_to(op.type); }

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(
    ColorBlendStateConfig,
    blendEnable,
    srcColorBlendFactor,
    dstColorBlendFactor,
    colorBlendOp,
    srcAlphaBlendFactor,
    dstAlphaBlendFactor,
    alphaBlendOp
)

} // namespace vax::rhi