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

    // TODO: remove from here
    void updateTransforms(vax::ecs::World& world);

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
    struct DebugEntity final {
        vax::ecs::Entity entity;
        std::string name;
    };

    struct TransformEntry final {
        uint32_t depth;
        DebugEntity entity;
        DebugEntity parent;
        vax::ecs::TransformComponent* transform;
        vax::ecs::WorldTransformComponent* world;
    };

    dev::Logger _logger = dev::Logger("DrawAssembler");

    std::shared_ptr<vax::gfx::AssetsLibrary> _assetsLibrary;

    std::reference_wrapper<vax::rhi::SSBOManager> _ssboManager;

    uint32_t _maxInstances;

    std::vector<TransformEntry> _transformEntries;
    std::vector<int32_t> _entryIndexByEntity;
    std::vector<uint8_t> _isEntryUpdated;
    std::vector<vax::ecs::Entity> _dirtyEntities;

    std::vector<uint32_t> _modelInstanceOffsets;
    std::vector<uint32_t> _modelInstanceCursors;
};

} // namespace vax::gfx