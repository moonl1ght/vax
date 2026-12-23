#pragma once

#include <optional>
#include <vector>

#include "agentConfig.h"
#include "drawableModel.h"
#include "droidAgentConfig.h"
#include "modelLoader.h"
#include "prefab.h"
#include "resourceManager.h"
#include "textureGpuUploader.h"

namespace vax::droid {

class UrdfLoader final {
    struct UrdfAgent final {
        gfx::Prefab prefab;
        std::vector<gfx::DrawableModel> models;
        droid::DroidAgentConfig agent;
    };

    UrdfLoader(rhi::ResourceManager& resourceManager, rhi::TextureGpuUploader& textureGpuUploader) noexcept
        : _resourceManager(resourceManager)
        , _textureGpuUploader(textureGpuUploader) {};

    ~UrdfLoader() = default;

    UrdfLoader(const UrdfLoader&) noexcept = delete;
    UrdfLoader& operator=(const UrdfLoader&) noexcept = delete;
    UrdfLoader(UrdfLoader&&) noexcept = delete;
    UrdfLoader& operator=(UrdfLoader&&) noexcept = delete;

    std::optional<UrdfAgent> load(const scene::AgentConfig& config) const noexcept;

  private:
    std::reference_wrapper<vax::rhi::ResourceManager> _resourceManager;
    std::reference_wrapper<vax::rhi::TextureGpuUploader> _textureGpuUploader;

    std::unique_ptr<gfx::ModelLoader> _modelLoader;
};

} // namespace vax::droid