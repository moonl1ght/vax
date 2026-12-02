#pragma once

#include "logger.h"
#include "world.h"
#include "worldSnapshot.h"

namespace vax::ecs {

class WorldSnapshotWriter final {
  public:
    WorldSnapshotWriter() = default;
    ~WorldSnapshotWriter() = default;

    WorldSnapshotWriter(const WorldSnapshotWriter&) = delete;
    WorldSnapshotWriter& operator=(const WorldSnapshotWriter&) = delete;
    WorldSnapshotWriter(WorldSnapshotWriter&&) noexcept = delete;
    WorldSnapshotWriter& operator=(WorldSnapshotWriter&&) noexcept = delete;

    void write(WorldSnapshot& snapshot, uint32_t slotIndex, const ecs::World& world) noexcept;

  private:
    dev::Logger _logger = dev::Logger("WorldSnapshotWriter");

    static constexpr uint8_t AllSlotsMask = 0b111;
    std::vector<uint8_t> _entityPendingUpdateMasks;
};

} // namespace vax::ecs