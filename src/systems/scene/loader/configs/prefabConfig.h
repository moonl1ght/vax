#pragma once

#include "colorPalette.h"
#include "jsonGlm.h"
#include "jsonOptional.h"
#include "materialConfig.h"
#include "transform.h"
#include <nlohmann/json.hpp>
#include <optional>
#include <string>
#include <variant>
#include <vector>

namespace vax::scene {
struct PrefabConfig final {
    enum class PrefabType { ASSET, PRESET };

    enum class AssetExtension { GLB, URDF, UNKNOWN };

    enum class PrimitiveType { CUBE, PLANE, SPHERE, ICOSPHERE, CYLINDER };

    struct CubePrimitiveConfig final {
        float width = 1.0f;
        float height = 1.0f;
        float depth = 1.0f;
    };

    struct PlanePrimitiveConfig final {
        float width = 1.0f;
        float height = 1.0f;
    };

    struct SpherePrimitiveConfig final {
        float radius = 1.0f;
        uint32_t segments = 32;
        uint32_t rings = 16;
    };

    struct IcospherePrimitiveConfig final {
        float radius = 1.0f;
        uint32_t subdivisions = 2;
    };

    struct CylinderPrimitiveConfig final {
        float radius = 0.5f;
        float height = 1.0f;
        uint32_t segments = 32;
    };

    using ShapeDescriptor = std::variant<
        CubePrimitiveConfig,
        PlanePrimitiveConfig,
        SpherePrimitiveConfig,
        IcospherePrimitiveConfig,
        CylinderPrimitiveConfig>;

    struct PrimitiveConfig final {
        PrimitiveType primitiveType;
        std::optional<CubePrimitiveConfig> cubeConfig;
        std::optional<PlanePrimitiveConfig> planeConfig;
        std::optional<SpherePrimitiveConfig> sphereConfig;
        std::optional<IcospherePrimitiveConfig> icosphereConfig;
        std::optional<CylinderPrimitiveConfig> cylinderConfig;
        gfx::Color color = gfx::ColorPalette::White;
        std::optional<MaterialConfig> materialConfig;

        ShapeDescriptor getShapeDescriptor() const {
            switch (primitiveType) {
            case PrimitiveType::CUBE:
                return cubeConfig.value_or(CubePrimitiveConfig{});
            case PrimitiveType::PLANE:
                return planeConfig.value_or(PlanePrimitiveConfig{});
            case PrimitiveType::SPHERE:
                return sphereConfig.value_or(SpherePrimitiveConfig{});
            case PrimitiveType::ICOSPHERE:
                return icosphereConfig.value_or(IcospherePrimitiveConfig{});
            case PrimitiveType::CYLINDER:
                return cylinderConfig.value_or(CylinderPrimitiveConfig{});
            }
            return CubePrimitiveConfig{};
        }
    };

    struct AssetConfig final {
        std::string path;

        AssetExtension getAssetExtension() const;

        const std::string_view getMainPath() const;
    };

    PrefabType prefabType;
    std::string id;
    std::optional<AssetConfig> assetConfig;
    std::optional<PrimitiveConfig> primitiveConfig;
};

NLOHMANN_JSON_SERIALIZE_ENUM(
    PrefabConfig::PrefabType,
    {
    {PrefabConfig::PrefabType::ASSET, "asset"},
    {PrefabConfig::PrefabType::PRESET, "preset"},
    }
)

NLOHMANN_JSON_SERIALIZE_ENUM(
    PrefabConfig::PrimitiveType,
    {
    {PrefabConfig::PrimitiveType::CUBE, "cube"},
    {PrefabConfig::PrimitiveType::PLANE, "plane"},
    {PrefabConfig::PrimitiveType::SPHERE, "sphere"},
    {PrefabConfig::PrimitiveType::ICOSPHERE, "icosphere"},
    {PrefabConfig::PrimitiveType::CYLINDER, "cylinder"},
    }
)

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(PrefabConfig::CubePrimitiveConfig, width, height, depth)

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(PrefabConfig::PlanePrimitiveConfig, width, height)

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(PrefabConfig::SpherePrimitiveConfig, radius, segments, rings)

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(PrefabConfig::IcospherePrimitiveConfig, radius, subdivisions)

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(PrefabConfig::CylinderPrimitiveConfig, radius, height, segments)

inline void to_json(nlohmann::json& json, const PrefabConfig::PrimitiveConfig& config) {
    json = {
        {"primitiveType", config.primitiveType},
        {"cubeConfig", config.cubeConfig},
        {"planeConfig", config.planeConfig},
        {"sphereConfig", config.sphereConfig},
        {"icosphereConfig", config.icosphereConfig},
        {"cylinderConfig", config.cylinderConfig},
        {"color", config.color},
        {"materialConfig", config.materialConfig},
    };
}

inline void from_json(const nlohmann::json& json, PrefabConfig::PrimitiveConfig& config) {
    PrefabConfig::PrimitiveConfig defaults;
    config.cubeConfig = json.value("cubeConfig", std::optional<PrefabConfig::CubePrimitiveConfig>{});
    config.planeConfig = json.value("planeConfig", std::optional<PrefabConfig::PlanePrimitiveConfig>{});
    config.sphereConfig = json.value("sphereConfig", std::optional<PrefabConfig::SpherePrimitiveConfig>{});
    config.icosphereConfig = json.value("icosphereConfig", std::optional<PrefabConfig::IcospherePrimitiveConfig>{});
    config.cylinderConfig = json.value("cylinderConfig", std::optional<PrefabConfig::CylinderPrimitiveConfig>{});
    config.color = json.value("color", defaults.color);
    config.materialConfig = json.value("materialConfig", std::optional<MaterialConfig>{});

    if (json.contains("primitiveType")) {
        json.at("primitiveType").get_to(config.primitiveType);
        return;
    }
    int filledCount = config.cubeConfig.has_value() + config.planeConfig.has_value() + config.sphereConfig.has_value() +
                      config.icosphereConfig.has_value() + config.cylinderConfig.has_value();
    if (filledCount != 1) {
        throw nlohmann::json::other_error::create(
            501, "primitiveType is required unless exactly one shape descriptor is filled", &json
        );
    }
    if (config.cubeConfig) {
        config.primitiveType = PrefabConfig::PrimitiveType::CUBE;
    } else if (config.planeConfig) {
        config.primitiveType = PrefabConfig::PrimitiveType::PLANE;
    } else if (config.sphereConfig) {
        config.primitiveType = PrefabConfig::PrimitiveType::SPHERE;
    } else if (config.icosphereConfig) {
        config.primitiveType = PrefabConfig::PrimitiveType::ICOSPHERE;
    } else {
        config.primitiveType = PrefabConfig::PrimitiveType::CYLINDER;
    }
}

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(PrefabConfig::AssetConfig, path)

inline void to_json(nlohmann::json& json, const PrefabConfig& config) {
    json = {
        {"prefabType", config.prefabType},
        {"id", config.id},
        {"assetConfig", config.assetConfig},
        {"primitiveConfig", config.primitiveConfig},
    };
}

inline void from_json(const nlohmann::json& json, PrefabConfig& config) {
    json.at("prefabType").get_to(config.prefabType);
    json.at("id").get_to(config.id);
    config.assetConfig = json.value("assetConfig", std::optional<PrefabConfig::AssetConfig>{});
    config.primitiveConfig = json.value("primitiveConfig", std::optional<PrefabConfig::PrimitiveConfig>{});
}
} // namespace vax::scene