#pragma once

#include "passNode.h"

namespace vax::gfx {

class BarrierPass final : public PassNode {
  public:
    BarrierPass(const std::string& id)
        : PassNode(id) {};

    ~BarrierPass() override = default;

    BarrierPass(const BarrierPass&) = delete;
    BarrierPass(BarrierPass&&) = default;
    BarrierPass& operator=(const BarrierPass&) = delete;
    BarrierPass& operator=(BarrierPass&&) = default;

    void runPass(RunPassInfo& runPassInfo) override;

  private:
};

} // namespace vax::gfx