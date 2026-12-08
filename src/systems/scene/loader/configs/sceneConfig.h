#pragma once

#include "colliderConfig.h"
#include "editorConfig.h"
#include "jsonOptional.h"
#include "objectConfig.h"
#include "physicsBodyConfig.h"
#include "prefabConfig.h"
#include <nlohmann/json.hpp>
#include <optional>
#include <ranges>
#include <string>
#include <unordered_map>
#include <vector>

namespace vax::scene {

struct SceneConfig final {

    std::string name;
    std::optional<EditorConfig> editorConfig;
    std::vector<ObjectConfig> objects;
    std::unordered_map<std::string, PrefabConfig> prefabs;
    std::unordered_map<std::string, physics::PhysicsBodyConfig> physicsBodies;
    physics::ColliderConfig colliders;

    auto forEachObjectOfType(ObjectConfig::Type type) const {
        return objects | std::views::filter([type](const ObjectConfig& object) { return object.type == type; });
    }
};

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(
    SceneConfig, name, editorConfig, objects, prefabs, physicsBodies, colliders
)

} // namespace vax::scene