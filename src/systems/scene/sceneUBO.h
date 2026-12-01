#pragma once

#include "buffer.h"
#include "light.h"
#include "logger.h"
#include "resourceManager.h"

namespace vax::scene {

class SceneUBO final {
  public:
    enum class CameraUBOSlot : uint32_t {
        MAIN_CAMERA = 0,
        SUN_LIGHT_CAMERA = 1,
        AGENT_CAMERA = 2,
        GIZMO_CAMERA = 3,
        SLOTS_COUNT = 4,
    };

    struct CameraUBOs final {
        UniformBufferObject mainCamera = {};
        UniformBufferObject sunLightCamera = {};
        UniformBufferObject agentCamera = {};
        UniformBufferObject gizmoCamera = {};
    };

    struct LightsInfo final {
        std::vector<gfx::Light> lights;
        uint32_t shadowMapIndex = 0;
    };

    explicit SceneUBO(rhi::Device& device, rhi::ResourceManager& resourceManager, uint32_t framesInFlight)
        : _framesInFlight(framesInFlight)
        , _uniformBufferStride(static_cast<uint32_t>(device.minUniformBufferOffsetAlignment<UniformBufferObject>()))
        , _device(device)
        , _resourceManager(resourceManager) {};

    ~SceneUBO() = default;

    SceneUBO(const SceneUBO&) = delete;
    SceneUBO& operator=(const SceneUBO&) = delete;
    SceneUBO(SceneUBO&&) = delete;
    SceneUBO& operator=(SceneUBO&&) = delete;

    bool load() noexcept;

    void writeIntoUBODescriptorSet(VkDescriptorSet descriptorSet) noexcept;

    void update(uint32_t frameIndex, const CameraUBOs& cameraUBOs, LightsInfo& lightsInfo) noexcept;

  private:
    dev::Logger _logger = dev::Logger("SceneUBO");

    const uint32_t _framesInFlight;
    const uint32_t _uniformBufferStride;

    std::reference_wrapper<rhi::Device> _device;
    std::reference_wrapper<rhi::ResourceManager> _resourceManager;

    std::vector<rhi::AnyBuffer*> _cameraUBOs;
    std::vector<rhi::AnyBuffer*> _lightUBOs;
};

} // namespace vax::scene