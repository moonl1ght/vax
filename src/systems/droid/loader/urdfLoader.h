#pragma once

#include <optional>

#include "agentConfig.h"
#include "assetsLibrary.h"
#include "drawableModel.h"
#include "droid.h"
#include "logger.h"
#include "modelLoader.h"
#include "resourceManager.h"
#include "textureGpuUploader.h"
#include "world.h"

namespace vax::droid {

class UrdfLoader final {
  public:
    UrdfLoader(
        const rhi::Device& device,
        rhi::ResourceManager& resourceManager,
        rhi::TextureGpuUploader& textureGpuUploader,
        rhi::DescriptorRegistry& descriptorRegistry,
        gfx::AssetsLibrary& assetsLibrary
    ) noexcept
        : _resourceManager(resourceManager)
        , _textureGpuUploader(textureGpuUploader)
        , _assetsLibrary(assetsLibrary) {
        _modelLoader =
            std::make_unique<gfx::ModelLoader>(device, resourceManager, textureGpuUploader, descriptorRegistry);
    };

    ~UrdfLoader() = default;

    UrdfLoader(const UrdfLoader&) noexcept = delete;
    UrdfLoader& operator=(const UrdfLoader&) noexcept = delete;
    UrdfLoader(UrdfLoader&&) noexcept = delete;
    UrdfLoader& operator=(UrdfLoader&&) noexcept = delete;

    std::optional<droid::Droid> load(const scene::AgentConfigWithId& config, ecs::World& world) const noexcept;

  private:
    dev::Logger _logger = dev::Logger("UrdfLoader");

    std::reference_wrapper<rhi::ResourceManager> _resourceManager;
    std::reference_wrapper<rhi::TextureGpuUploader> _textureGpuUploader;
    std::reference_wrapper<gfx::AssetsLibrary> _assetsLibrary;

    std::unique_ptr<gfx::ModelLoader> _modelLoader;
};

} // namespace vax::droid