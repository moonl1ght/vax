#pragma once

#include <filesystem>
#include <optional>
#include <string>

#include "logger.h"
#include "pipelineConfig.h"
#include "rendererConfig.h"
#include "rendererSetupContext.h"

namespace vax::gfx {

class RendererConfigLoader final {
  public:
    explicit RendererConfigLoader() noexcept {};

    ~RendererConfigLoader() = default;

    RendererConfigLoader(const RendererConfigLoader&) = delete;
    RendererConfigLoader(RendererConfigLoader&&) = delete;
    RendererConfigLoader& operator=(const RendererConfigLoader&) = delete;
    RendererConfigLoader& operator=(RendererConfigLoader&&) = delete;

    std::optional<RendererSetupContext> loadConfig(const std::string& configPath);

  private:
    dev::Logger _logger = dev::Logger("RendererConfigLoader");

    template <typename T> std::optional<T> _readJson(const std::filesystem::path& path) const;

    std::optional<rhi::Pipelines>
    _selectPipelines(const rhi::Pipelines& library, const RendererConfig& rendererConfig) const;

    bool _validatePipeline(
        const std::string& name,
        const rhi::PipelineConfigV2& pipeline,
        const rhi::Pipelines& library,
        const RendererConfig& rendererConfig
    ) const;
};

} // namespace vax::gfx
