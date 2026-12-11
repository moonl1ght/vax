#pragma once

#include <optional>
#include <string>

#include "camera.h"
#include "drawContext.h"
#include "indirectDrawController.h"
#include "sceneUBO.h"
#include "shaderResourceHandle.h"

namespace vax::gfx {

struct SceneDrawData final {
    using DrawRange = IndirectDrawController::DrawRange;

    struct Handles final {
        StructuredBufferShaderHandle vertices;
        StructuredBufferShaderHandle instances;
        StructuredBufferShaderHandle drawData;
        StructuredBufferShaderHandle materials;
        StructuredBufferShaderHandle environmentMaps;
    };

    struct VkContext final {
        VkBuffer indexBuffer = VK_NULL_HANDLE;
        VkPipelineLayout pipelineLayout = VK_NULL_HANDLE;
        VkDescriptorSet uboDescriptorSet = VK_NULL_HANDLE;
        uint32_t frameUniformStride = 0;
    };

    SceneDrawData(IndirectDrawController& indirectDrawController, Handles handles, VkContext vkContext, Camera camera)
        : _indirectDrawController(indirectDrawController)
        , _handles(handles)
        , _vkContext(vkContext)
        , _camera(camera) {}

    template <typename MakePushConstants>
    void drawRange(
        const DrawContext& drawContext,
        const std::string& name,
        std::optional<scene::SceneUBO::CameraUBOSlot> slot,
        MakePushConstants&& makePushConstants
    ) const noexcept {
        auto range = _indirectDrawController.getDrawRange(name);
        if (!range) [[unlikely]] {
            return;
        }
        _bindIndexBuffer(drawContext);
        _bindCameraUBOSlot(drawContext, slot.value_or(scene::SceneUBO::CameraUBOSlot::MAIN_CAMERA));
        const auto pushConstants = makePushConstants(*range, _handles);
        _pushConstants(drawContext, &pushConstants, sizeof(pushConstants));
        _indirectDrawController.drawRange(drawContext.commandBuffer, drawContext.currentFrame, name);
    }

    const Handles& handles() const noexcept { return _handles; }

    const VkContext& vkContext() const noexcept { return _vkContext; }

    const Camera& getCamera() const noexcept { return _camera; }

  private:
    IndirectDrawController& _indirectDrawController;
    Handles _handles;
    VkContext _vkContext;
    Camera _camera;

    void _bindIndexBuffer(const DrawContext& drawContext) const noexcept;

    void _bindCameraUBOSlot(const DrawContext& drawContext, scene::SceneUBO::CameraUBOSlot slot) const noexcept;

    void _pushConstants(const DrawContext& drawContext, const void* data, uint32_t size) const noexcept;
};

} // namespace vax::gfx
