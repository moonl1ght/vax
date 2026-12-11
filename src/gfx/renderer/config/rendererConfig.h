#pragma once

#include "pipelineConfig.h"
#include "swapchainConfig.h"

namespace vax::gfx {

struct RendererConfig final {
    std::optional<rhi::SwapchainConfig> swapchainConfig;
    std::vector<std::string> pipelineNames;
    std::string pipelinesListPath;
    
};

} // namespace vax::gfx