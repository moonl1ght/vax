#pragma once

#include "pipelineConfig.h"
#include "rendererConfig.h"

namespace vax::gfx {

struct RendererSetupContext final {
    gfx::RendererConfig rendererConfig;
    rhi::Pipelines pipelines;
};

} // namespace vax::gfx