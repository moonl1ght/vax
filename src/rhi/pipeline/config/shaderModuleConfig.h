#pragma once

#include <nlohmann/json.hpp>
#include <string>
#include <vector>
#include <vulkan/vulkan.h>

namespace vax::rhi {
struct EntryPointConfig final {
    enum class Stage {
        Vertex,
        Fragment,
        Compute,
        Geometry,
        Task,
        Mesh,
    };

    static EntryPointConfig Vertex(const std::string& name) { return EntryPointConfig{name, Stage::Vertex}; }

    static EntryPointConfig Fragment(const std::string& name) { return EntryPointConfig{name, Stage::Fragment}; }

    static EntryPointConfig Compute(const std::string& name) { return EntryPointConfig{name, Stage::Compute}; }

    std::string name;
    Stage stage;

    VkShaderStageFlags vkStage() const noexcept {
        switch (stage) {
        case Stage::Vertex:
            return VK_SHADER_STAGE_VERTEX_BIT;
        case Stage::Fragment:
            return VK_SHADER_STAGE_FRAGMENT_BIT;
        case Stage::Compute:
            return VK_SHADER_STAGE_COMPUTE_BIT;
        case Stage::Geometry:
            return VK_SHADER_STAGE_GEOMETRY_BIT;
        case Stage::Task:
            return VK_SHADER_STAGE_TASK_BIT_NV;
        case Stage::Mesh:
            return VK_SHADER_STAGE_MESH_BIT_NV;
        }
    }
};

struct ShaderModuleConfig final {

    static ShaderModuleConfig Compute(const std::string& name, const std::string& computeName = "compute_main") {
        return ShaderModuleConfig{name, {EntryPointConfig::Compute(computeName)}};
    }

    static ShaderModuleConfig GraphicsVF(
        const std::string& name,
        const std::string& vertexName = "vertex_main",
        const std::string& fragmentName = "fragment_main"
    ) {
        return ShaderModuleConfig{
            name, {EntryPointConfig::Vertex(vertexName), EntryPointConfig::Fragment(fragmentName)}
        };
    }

    static ShaderModuleConfig GraphicsV(const std::string& name, const std::string& vertexName = "vertex_main") {
        return ShaderModuleConfig{name, {EntryPointConfig::Vertex(vertexName)}};
    }

    std::string name;
    std::vector<EntryPointConfig> entryPoints;
};

NLOHMANN_JSON_SERIALIZE_ENUM(
    vax::rhi::EntryPointConfig::Stage,
    {
    {vax::rhi::EntryPointConfig::Stage::Vertex, "vertex"},
    {vax::rhi::EntryPointConfig::Stage::Fragment, "fragment"},
    {vax::rhi::EntryPointConfig::Stage::Compute, "compute"},
    {vax::rhi::EntryPointConfig::Stage::Geometry, "geometry"},
    {vax::rhi::EntryPointConfig::Stage::Task, "task"},
    {vax::rhi::EntryPointConfig::Stage::Mesh, "mesh"},
    }
)

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(vax::rhi::EntryPointConfig, name, stage)

NLOHMANN_DEFINE_TYPE_NON_INTRUSIVE_WITH_DEFAULT(vax::rhi::ShaderModuleConfig, name, entryPoints)

} // namespace vax::rhi
