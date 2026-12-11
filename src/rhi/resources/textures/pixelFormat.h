#pragma once

#include <nlohmann/json.hpp>

#include "vulkanCommon.h"

namespace vax::rhi {

struct PixelFormat {
    enum class Format {
        RGBA8_UNORM,
        RGBA8_SRGB,
        BGRA8_UNORM,
        BGRA8_SRGB,
        RGBA16_SFLOAT,
        RG16_SFLOAT,
        R32_SFLOAT,
        R32_UINT,
        D32_SFLOAT,
        D24_UNORM_S8
    };

    Format format;

    VkFormat vkFormat() const noexcept {
        switch (format) {
        case Format::RGBA8_UNORM:
            return VK_FORMAT_R8G8B8A8_UNORM;
        case Format::RGBA8_SRGB:
            return VK_FORMAT_R8G8B8A8_SRGB;
        case Format::BGRA8_UNORM:
            return VK_FORMAT_B8G8R8A8_UNORM;
        case Format::BGRA8_SRGB:
            return VK_FORMAT_B8G8R8A8_SRGB;
        case Format::RGBA16_SFLOAT:
            return VK_FORMAT_R16G16B16A16_SFLOAT;
        case Format::RG16_SFLOAT:
            return VK_FORMAT_R16G16_SFLOAT;
        case Format::R32_SFLOAT:
            return VK_FORMAT_R32_SFLOAT;
        case Format::R32_UINT:
            return VK_FORMAT_R32_UINT;
        case Format::D32_SFLOAT:
            return VK_FORMAT_D32_SFLOAT;
        case Format::D24_UNORM_S8:
            return VK_FORMAT_D24_UNORM_S8_UINT;
        default:
            return VK_FORMAT_UNDEFINED;
        }
    }
};

NLOHMANN_JSON_SERIALIZE_ENUM(
    vax::rhi::PixelFormat::Format,
    {
    {vax::rhi::PixelFormat::Format::RGBA8_UNORM, "rgba8_unorm"},
    {vax::rhi::PixelFormat::Format::RGBA8_SRGB, "rgba8_srgb"},
    {vax::rhi::PixelFormat::Format::BGRA8_UNORM, "bgra8_unorm"},
    {vax::rhi::PixelFormat::Format::BGRA8_SRGB, "bgra8_srgb"},
    {vax::rhi::PixelFormat::Format::RGBA16_SFLOAT, "rgba16f"},
    {vax::rhi::PixelFormat::Format::RG16_SFLOAT, "rg16f"},
    {vax::rhi::PixelFormat::Format::R32_SFLOAT, "r32f"},
    {vax::rhi::PixelFormat::Format::R32_UINT, "r32ui"},
    {vax::rhi::PixelFormat::Format::D32_SFLOAT, "d32f"},
    {vax::rhi::PixelFormat::Format::D24_UNORM_S8, "d24s8"},
    }
)

inline void to_json(nlohmann::json& j, const PixelFormat& pixelFormat) { j = pixelFormat.format; }

inline void from_json(const nlohmann::json& j, PixelFormat& pixelFormat) { j.get_to(pixelFormat.format); }

} // namespace vax::rhi