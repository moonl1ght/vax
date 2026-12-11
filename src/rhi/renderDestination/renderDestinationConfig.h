#pragma once

#include <cstdint>
#include <nlohmann/json.hpp>
#include <optional>
#include <string>
#include <vector>

#include "jsonOptional.h"
#include "pixelFormat.h"

namespace vax::rhi {

struct RenderDestinationConfig {
    struct LoadOpperation {
        enum class Type {
            clear,
            load,
            dontCare,
        };

        Type type = Type::clear;

        VkAttachmentLoadOp vkLoadOp() const noexcept {
            switch (type) {
            case Type::clear:
                return VK_ATTACHMENT_LOAD_OP_CLEAR;
            case Type::load:
                return VK_ATTACHMENT_LOAD_OP_LOAD;
            case Type::dontCare:
                return VK_ATTACHMENT_LOAD_OP_DONT_CARE;
            default:
                return VK_ATTACHMENT_LOAD_OP_DONT_CARE;
            }
        }
    };

    struct StoreOpperation {
        enum class Type {
            store,
            dontCare,
        };

        Type type = Type::store;

        VkAttachmentStoreOp vkStoreOp() const noexcept {
            switch (type) {
            case Type::store:
                return VK_ATTACHMENT_STORE_OP_STORE;
            case Type::dontCare:
                return VK_ATTACHMENT_STORE_OP_DONT_CARE;
            default:
                return VK_ATTACHMENT_STORE_OP_DONT_CARE;
            }
        }
    };

    struct ClearColorValue final {
        float r = 0.0f;
        float g = 0.0f;
        float b = 0.0f;
        float a = 0.0f;

        VkClearColorValue vkClearColorValue() const noexcept { return {.float32 = {r, g, b, a}}; }
    };

    struct ClearDepthValue final {
        float depth = 0.0f;
        uint8_t stencil = 0;

        VkClearDepthStencilValue vkClearDepthStencilValue() const noexcept {
            return {.depth = depth, .stencil = stencil};
        }
    };

    struct ColorAttachment final {
        std::string name;
        PixelFormat format;
        uint32_t width = 0;
        uint32_t height = 0;
        LoadOpperation loadOp;
        StoreOpperation storeOp;
        ClearColorValue clearColor;
        bool useSwapchainSize = true;
    };

    struct DepthAttachment final {
        PixelFormat format = {PixelFormat::Format::D32_SFLOAT};
        uint32_t width = 0;
        uint32_t height = 0;
        LoadOpperation loadOp;
        StoreOpperation storeOp;
        ClearDepthValue clearDepth;
        bool useSwapchainSize = true;
        bool singleDepthAttachment = true; // if false it will create depth for each frame in flight
    };

    struct SwapchainAttachment final {
        PixelFormat format;
        LoadOpperation loadOp;
        StoreOpperation storeOp;
        ClearColorValue clearColor;
    };

    std::optional<SwapchainAttachment> swapchainAttachment;
    std::vector<ColorAttachment> colorAttachments;
    std::optional<DepthAttachment> depthAttachment;
};

NLOHMANN_JSON_SERIALIZE_ENUM(
    vax::rhi::RenderDestinationConfig::LoadOpperation::Type,
    {
    {vax::rhi::RenderDestinationConfig::LoadOpperation::Type::clear, "clear"},
    {vax::rhi::RenderDestinationConfig::LoadOpperation::Type::load, "load"},
    {vax::rhi::RenderDestinationConfig::LoadOpperation::Type::dontCare, "dontCare"},
    }
)

NLOHMANN_JSON_SERIALIZE_ENUM(
    vax::rhi::RenderDestinationConfig::StoreOpperation::Type,
    {
    {vax::rhi::RenderDestinationConfig::StoreOpperation::Type::store, "store"},
    {vax::rhi::RenderDestinationConfig::StoreOpperation::Type::dontCare, "dontCare"},
    }
)

inline void to_json(nlohmann::json& j, const RenderDestinationConfig::LoadOpperation& op) { j = op.type; }

inline void from_json(const nlohmann::json& j, RenderDestinationConfig::LoadOpperation& op) { j.get_to(op.type); }

inline void to_json(nlohmann::json& j, const RenderDestinationConfig::StoreOpperation& op) { j = op.type; }

inline void from_json(const nlohmann::json& j, RenderDestinationConfig::StoreOpperation& op) { j.get_to(op.type); }

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(vax::rhi::RenderDestinationConfig::ClearColorValue, r, g, b, a)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(vax::rhi::RenderDestinationConfig::ClearDepthValue, depth, stencil)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(
    vax::rhi::RenderDestinationConfig::ColorAttachment,
    name,
    format,
    width,
    height,
    loadOp,
    storeOp,
    clearColor,
    useSwapchainSize
)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(
    vax::rhi::RenderDestinationConfig::DepthAttachment,
    format,
    width,
    height,
    loadOp,
    storeOp,
    clearDepth,
    useSwapchainSize,
    singleDepthAttachment
)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(
    vax::rhi::RenderDestinationConfig::SwapchainAttachment, format, loadOp, storeOp, clearColor
)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(
    vax::rhi::RenderDestinationConfig, swapchainAttachment, colorAttachments, depthAttachment
)

} // namespace vax::rhi