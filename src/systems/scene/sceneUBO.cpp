#include "sceneUBO.h"
#include "samplerManager.h"

using namespace vax;
using namespace vax::scene;

bool SceneUBO::load() noexcept {
    _cameraUBOs.reserve(_framesInFlight);
    _lightUBOs.reserve(_framesInFlight);

    bool hasError = false;

    for (size_t i = 0; i < _framesInFlight; ++i) {
        auto& bufferManager = _resourceManager.get().getBufferManager();
        auto allocation = bufferManager
                              .allocateBuffer(
                                  "camera_uniform_buffer_frame_" + std::to_string(i),
                                  _uniformBufferStride * static_cast<uint32_t>(SceneUBO::CameraUBOSlot::SLOTS_COUNT),
                                  VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                                  VMA_MEMORY_USAGE_CPU_TO_GPU,
                                  VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT
                              )
                              .value();
        if (!allocation.second) {
            _logger.error("Failed to allocate camera uniform buffer!");
            hasError = true;
            break;
        }
        allocation.second->map();
        _cameraUBOs.push_back(allocation.second);
        auto lightAllocation = bufferManager
                                   .allocateBuffer(
                                       "scene_light_uniform_buffer_frame_" + std::to_string(i),
                                       sizeof(LightUBO),
                                       VK_BUFFER_USAGE_UNIFORM_BUFFER_BIT,
                                       VMA_MEMORY_USAGE_CPU_TO_GPU,
                                       VMA_ALLOCATION_CREATE_HOST_ACCESS_SEQUENTIAL_WRITE_BIT
                                   )
                                   .value();
        if (!lightAllocation.second) {
            _logger.error("Failed to allocate light uniform buffer!");
            hasError = true;
            break;
        }
        lightAllocation.second->map();
        _lightUBOs.push_back(lightAllocation.second);
    }

    return !hasError;
}

void SceneUBO::writeIntoUBODescriptorSet(VkDescriptorSet descriptorSet) noexcept {
    for (uint32_t i = 0; i < _framesInFlight; ++i) {
        VkDescriptorBufferInfo frameBufferInfo{
            .buffer = _cameraUBOs[i]->vkBuffer(),
            .offset = 0,
            .range = sizeof(UniformBufferObject),
        };
        VkDescriptorBufferInfo lightBufferInfo{
            .buffer = _lightUBOs[i]->vkBuffer(),
            .offset = 0,
            .range = sizeof(LightUBO),
        };
        std::array<VkWriteDescriptorSet, 2> writes{
            VkWriteDescriptorSet{
            .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
            .dstSet = descriptorSet,
            .dstBinding = FRAME_UNIFORM_BUFFER_INDEX,
            .dstArrayElement = 0,
            .descriptorCount = 1,
            .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER_DYNAMIC,
            .pBufferInfo = &frameBufferInfo,
            },
            VkWriteDescriptorSet{
            .sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET,
            .dstSet = descriptorSet,
            .dstBinding = LIGHT_UNIFORM_BUFFER_INDEX,
            .dstArrayElement = 0,
            .descriptorCount = 1,
            .descriptorType = VK_DESCRIPTOR_TYPE_UNIFORM_BUFFER,
            .pBufferInfo = &lightBufferInfo,
            },
        };
        vkUpdateDescriptorSets(
            _device.get().vkDevice(), static_cast<uint32_t>(writes.size()), writes.data(), 0, nullptr
        );
    }
}

void SceneUBO::update(uint32_t frameIndex, const CameraUBOs& cameraUBOs, LightsInfo& lightsInfo) noexcept {
    if (auto mappedMemory = _cameraUBOs[frameIndex]->mappedMemory()) [[likely]] {
        uint8_t* mappedPtr = static_cast<uint8_t*>(mappedMemory.value());
        auto slotOffset = [this](scene::SceneUBO::CameraUBOSlot slot) {
            return static_cast<uint32_t>(slot) * _uniformBufferStride;
        };
        memcpy(
            mappedPtr + slotOffset(scene::SceneUBO::CameraUBOSlot::MAIN_CAMERA),
            &cameraUBOs.mainCamera,
            sizeof(cameraUBOs.mainCamera)
        );
        memcpy(
            mappedPtr + slotOffset(scene::SceneUBO::CameraUBOSlot::SUN_LIGHT_CAMERA),
            &cameraUBOs.sunLightCamera,
            sizeof(cameraUBOs.sunLightCamera)
        );
        memcpy(
            mappedPtr + slotOffset(scene::SceneUBO::CameraUBOSlot::AGENT_CAMERA),
            &cameraUBOs.agentCamera,
            sizeof(cameraUBOs.agentCamera)
        );
        memcpy(
            mappedPtr + slotOffset(scene::SceneUBO::CameraUBOSlot::GIZMO_CAMERA),
            &cameraUBOs.gizmoCamera,
            sizeof(cameraUBOs.gizmoCamera)
        );
    } else {
        _logger.error("Failed to get mapped memory!");
    }

    auto lightMappedMemory = _lightUBOs[frameIndex]->mappedMemory();
    if (lightMappedMemory.has_value()) [[likely]] {
        auto lightData = static_cast<LightUBO*>(lightMappedMemory.value());
        lightData->lightCount = lightsInfo.lights.size();
        for (auto& light : lightsInfo.lights) {
            auto lightUbo = light.lightUBOIndex();
            lightData->lights[lightUbo].lightSpaceMatrix =
                light.camera().projectionMatrix() * light.camera().viewMatrix();
            lightData->lights[lightUbo].position = glm::vec4(light.camera().position(), 1.0f);
            lightData->lights[lightUbo].color = glm::vec4(light.getColor(), 1.0f);
            lightData->lights[lightUbo].shadowMapIndex = lightsInfo.shadowMapIndex;
            lightData->lights[lightUbo].radius = light.getRadius();
            auto pbrSampler = _resourceManager.get().samplerManager().getGlobalSampler(
                rhi::SamplerManager::GlobalSampler::PBRSampler
            );
            if (pbrSampler) [[likely]] {
                lightData->lights[lightUbo].shadowMapSamplerIndex = pbrSampler->shaderHandle.index;
            } else {
                _logger.error("PBR sampler is missing!");
            }
        }
    } else {
        _logger.error("Failed to get mapped memory!");
    }
}