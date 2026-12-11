#pragma once

#include <nlohmann/json.hpp>

#include "pixelFormat.h"

namespace vax::rhi {

struct SwapchainConfig {
    PixelFormat preferredFormat;
    PixelFormat fallbackFormat;
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE(vax::rhi::SwapchainConfig, preferredFormat, fallbackFormat)

} // namespace vax::rhi