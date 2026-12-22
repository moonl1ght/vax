#pragma once

#include <optional>
#include <vector>

#include "agentConfig.h"
#include "drawableModel.h"
#include "droidAgent.h"
#include "prefab.h"

namespace vax::droid {

class UrdfLoader final {
    struct UrdfAgent final {
        gfx::Prefab prefab;
        std::vector<gfx::DrawableModel> models;
        droid::DroidAgent agent;
    };

    UrdfLoader() noexcept = delete;

    ~UrdfLoader() = default;

    UrdfLoader(const UrdfLoader&) noexcept = delete;
    UrdfLoader& operator=(const UrdfLoader&) noexcept = delete;
    UrdfLoader(UrdfLoader&&) noexcept = delete;
    UrdfLoader& operator=(UrdfLoader&&) noexcept = delete;

    std::optional<UrdfAgent> load(const scene::AgentConfig& config) const noexcept;
};

} // namespace vax::droid