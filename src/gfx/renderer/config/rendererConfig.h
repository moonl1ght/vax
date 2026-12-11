#pragma once

#include <nlohmann/json.hpp>
#include <optional>
#include <string>
#include <vector>

#include "jsonOptional.h"
#include "swapchainConfig.h"

namespace vax::gfx {

struct RendererConfig final {
    std::optional<rhi::SwapchainConfig> swapchainConfig;
    std::vector<std::string> pipelineNames;
    std::string pipelinesListPath;
    std::vector<std::string> uiRenderDestinations;
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(
    RendererConfig, swapchainConfig, pipelineNames, pipelinesListPath, uiRenderDestinations
)

} // namespace vax::gfx
