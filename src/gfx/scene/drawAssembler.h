#pragma once

#include <cstdint>
#include <memory>
#include <vector>

#include "assetsLibrary.h"
#include "components.h"
#include "indirectDrawController.h"
#include "logger.h"
#include "sceneSnapshot.h"
#include "ssboManager.h"
#include "world.h"

namespace vax::gfx {

class DrawAssembler final {
  public:
    explicit DrawAssembler(
        std::shared_ptr<vax::gfx::AssetsLibrary> assetsLibrary,
        vax::rhi::SSBOManager& ssboManager,
        uint32_t maxInstances
    ) noexcept
        : _assetsLibrary(std::move(assetsLibrary))
        , _ssboManager(ssboManager)
        , _maxInstances(maxInstances) {};

    ~DrawAssembler() = default;

    DrawAssembler(const DrawAssembler& other) = delete;
    DrawAssembler& operator=(const DrawAssembler& other) = delete;
    DrawAssembler(DrawAssembler&& other) noexcept = delete;
    DrawAssembler& operator=(DrawAssembler&& other) noexcept = delete;

    uint32_t assemble(
        vax::ecs::World& world,
        vax::gfx::IndirectDrawController& indirectDrawController,
        uint32_t frameIndex,
        uint32_t baseInstance
    ) noexcept;

    uint32_t assemble(
        const scene::SceneSnapshot& sceneSnapshot,
        vax::gfx::IndirectDrawController& indirectDrawController,
        uint32_t frameIndex,
        uint32_t baseInstance
    ) noexcept;

  private:
    dev::Logger _logger = dev::Logger("DrawAssembler");

    std::shared_ptr<vax::gfx::AssetsLibrary> _assetsLibrary;

    std::reference_wrapper<vax::rhi::SSBOManager> _ssboManager;

    uint32_t _maxInstances;

    std::vector<uint32_t> _modelInstanceOffsets;
    std::vector<uint32_t> _modelInstanceCursors;

    bool _hasDirtyParent(const vax::ecs::World& world, vax::ecs::Entity entity) const noexcept;

    void _updateSubtreeTransforms(vax::ecs::World& world, vax::ecs::Entity root) noexcept;
};

} // namespace vax::gfx