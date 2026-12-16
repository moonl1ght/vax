#pragma once

#include <nlohmann/json.hpp>
#include <string>
#include <unordered_map>

#include "pixelFormat.h"

namespace vax::rhi {

struct AttachmentConfig {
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

    std::unordered_map<std::string, ColorAttachment> colorAttachments;
    std::unordered_map<std::string, DepthAttachment> depthAttachments;
    std::unordered_map<std::string, SwapchainAttachment> swapchainAttachments;
};

NLOHMANN_JSON_SERIALIZE_ENUM(
    vax::rhi::AttachmentConfig::LoadOpperation::Type,
    {
    {vax::rhi::AttachmentConfig::LoadOpperation::Type::clear, "clear"},
    {vax::rhi::AttachmentConfig::LoadOpperation::Type::load, "load"},
    {vax::rhi::AttachmentConfig::LoadOpperation::Type::dontCare, "dontCare"},
    }
)

NLOHMANN_JSON_SERIALIZE_ENUM(
    vax::rhi::AttachmentConfig::StoreOpperation::Type,
    {
    {vax::rhi::AttachmentConfig::StoreOpperation::Type::store, "store"},
    {vax::rhi::AttachmentConfig::StoreOpperation::Type::dontCare, "dontCare"},
    }
)

inline void to_json(nlohmann::json& j, const AttachmentConfig::LoadOpperation& op) { j = op.type; }

inline void from_json(const nlohmann::json& j, AttachmentConfig::LoadOpperation& op) { j.get_to(op.type); }

inline void to_json(nlohmann::json& j, const AttachmentConfig::StoreOpperation& op) { j = op.type; }

inline void from_json(const nlohmann::json& j, AttachmentConfig::StoreOpperation& op) { j.get_to(op.type); }

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(vax::rhi::AttachmentConfig::ClearColorValue, r, g, b, a)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(vax::rhi::AttachmentConfig::ClearDepthValue, depth, stencil)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(
    vax::rhi::AttachmentConfig::ColorAttachment, format, width, height, loadOp, storeOp, clearColor, useSwapchainSize
)
NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(
    vax::rhi::AttachmentConfig::DepthAttachment,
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
    vax::rhi::AttachmentConfig::SwapchainAttachment, format, loadOp, storeOp, clearColor
)

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(
    vax::rhi::AttachmentConfig, colorAttachments, depthAttachments, swapchainAttachments
)

} // namespace vax::rhi