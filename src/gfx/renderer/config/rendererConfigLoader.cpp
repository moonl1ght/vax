#include "rendererConfigLoader.h"

#include <fstream>
#include <unordered_set>

using namespace vax;
using namespace vax::gfx;

std::optional<RendererSetupContext> RendererConfigLoader::loadConfig(const std::string& configPath) {
    const std::filesystem::path rendererConfigPath(configPath);

    auto rendererConfig = _readJson<gfx::RendererConfig>(rendererConfigPath);
    if (!rendererConfig) {
        return std::nullopt;
    }

    if (rendererConfig->pipelinesListPath.empty()) {
        _logger.error("'pipelinesListPath' is not set in ", rendererConfigPath);
        return std::nullopt;
    }

    std::filesystem::path pipelinesPath(rendererConfig->pipelinesListPath);
    if (pipelinesPath.is_relative()) {
        pipelinesPath = rendererConfigPath.parent_path() / pipelinesPath;
    }

    auto library = _readJson<rhi::Pipelines>(pipelinesPath);
    if (!library) {
        return std::nullopt;
    }

    auto pipelines = _selectPipelines(*library, *rendererConfig);
    if (!pipelines) {
        _logger.error("Renderer config ", rendererConfigPath, " is invalid");
        return std::nullopt;
    }

    return RendererSetupContext{
        .rendererConfig = std::move(*rendererConfig),
        .pipelines = std::move(*pipelines),
    };
}

template <typename T> std::optional<T> RendererConfigLoader::_readJson(const std::filesystem::path& path) const {
    std::ifstream file(path);
    if (!file.is_open()) {
        _logger.error("Failed to open ", path);
        return std::nullopt;
    }
    try {
        nlohmann::json json;
        file >> json;
        return json.get<T>();
    } catch (const nlohmann::json::exception& e) {
        _logger.error("Failed to parse ", path, ": ", e.what());
        return std::nullopt;
    }
}

std::optional<rhi::Pipelines>
RendererConfigLoader::_selectPipelines(const rhi::Pipelines& library, const RendererConfig& rendererConfig) const {
    rhi::Pipelines selected;
    std::unordered_set<std::string> selectedNames;
    selected.colorBlendStates = library.colorBlendStates;
    selected.attachments = library.attachments;
    bool valid = true;

    for (const auto& name : rendererConfig.pipelineNames) {
        if (!selectedNames.insert(name).second) {
            _logger.warning("Pipeline '", name, "' is listed twice, ignoring the duplicate");
            continue;
        }

        auto it = library.pipelines.find(name);
        if (it == library.pipelines.end()) {
            _logger.error("Unknown pipeline '", name, "'");
            valid = false;
            continue;
        }

        const auto& pipeline = it->second;
        if (!_validatePipeline(name, pipeline, library, rendererConfig)) {
            valid = false;
            continue;
        }

        if (pipeline.renderDestinationName) {
            const auto& destinationName = *pipeline.renderDestinationName;
            selected.renderDestinations.try_emplace(destinationName, library.renderDestinations.at(destinationName));
        }
        selected.pipelines.emplace(name, pipeline);
    }

    for (const auto& name : rendererConfig.uiRenderDestinations) {
        selected.renderDestinations.try_emplace(name, library.renderDestinations.at(name));
    }

    if (!valid) {
        return std::nullopt;
    }
    return selected;
}

bool RendererConfigLoader::_validatePipeline(
    const std::string& name,
    const rhi::PipelineConfig& pipeline,
    const rhi::Pipelines& library,
    const RendererConfig& rendererConfig
) const {
    using Type = rhi::PipelineConfig::Type;

    if (pipeline.shaderModuleConfig.entryPoints.empty()) {
        _logger.error("Pipeline '", name, "' has no shader entry points");
        return false;
    }

    if (pipeline.type == Type::COMPUTE) {
        if (pipeline.renderDestinationName) {
            _logger.warning(
                "Compute pipeline '",
                name,
                "' has a render destination '",
                *pipeline.renderDestinationName,
                "', it is ignored"
            );
        }
        return true;
    }

    if (!pipeline.renderDestinationName) {
        _logger.error("Graphics pipeline '", name, "' has no 'renderDestinationName'");
        return false;
    }

    const auto& destinationName = *pipeline.renderDestinationName;
    auto destination = library.renderDestinations.find(destinationName);
    if (destination == library.renderDestinations.end()) {
        _logger.error("Pipeline '", name, "' uses unknown render destination '", destinationName, "'");
        return false;
    }

    if (destination->second.swapchainAttachment && !rendererConfig.swapchainConfig) {
        _logger.error(
            "Pipeline '",
            name,
            "' needs a swapchain (destination '",
            destinationName,
            "'), but the renderer has no 'swapchainConfig'"
        );
        return false;
    }

    return true;
}
