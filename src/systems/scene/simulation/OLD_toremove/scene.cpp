#include "scene.h"
#include "base.h"
#include "camera.h"
#include "components.h"
#include "pbr.h"
#include "profiler.h"
#include "simple.h"
#include "swapchain.h"

using namespace vax;
using namespace vax::rhi;
using namespace vax::gfx;
using namespace vax::rl;

void Scene::load(const scene::SceneConfig& descriptor) {
    _descriptor = descriptor;

    _renderPassGraphDescriptor.update([&](vax::gfx::RenderPassGraphDescriptor& renderPassGraphDescriptor) {
        renderPassGraphDescriptor.withGizmo = descriptor.shouldDrawGizmo;
        renderPassGraphDescriptor.withSecondaryWindow = false;
    });

    _sceneUBO = std::make_unique<scene::SceneUBO>(
        *_vkEngine.get().device, _resourceManager.get(), vax::rhi::MAX_FRAMES_IN_FLIGHT
    );

    if (!_sceneUBO->load()) {
        _logger.error("Failed to load scene UBO!");
        return;
    }

    for (uint32_t i = 0; i < vax::rhi::MAX_FRAMES_IN_FLIGHT; ++i) {
        _sceneUBO->writeIntoUBODescriptorSet(_vkEngine.get().pipelineManager->uboDescriptorSet(i));
    }

    _indirectDrawController->setup(10000, _vkEngine.get().pipelineManager->descriptorRegistry());

    auto sunCamera = Camera();
    sunCamera.setPosition(glm::vec3(1.0f, 5.0f, 3.0f));
    auto swapchainExtent = _windowController.get().getWindow(0)->vkWindow()->swapchain()->swapchainExtent;
    sunCamera.setViewPortSize(vax::math::SizeUI(swapchainExtent));
    sunCamera.setProjection(Camera::Projection::orthographic);
    sunCamera.setViewSize(10.0f);
    _sunLight = Light(sunCamera);
    _sunLight.setLightUBOIndex(0);

    auto cameraPos = glm::vec3(1.0f, 5.0f, -3.0f);
    _mainCamera.setPosition(cameraPos);
    _gizmoCamera.setViewPortSize(vax::math::SizeUI(256, 256));
    _gizmoCamera.setProjection(Camera::Projection::orthographic);
    _gizmoCamera.setPosition(cameraPos);
    _gizmoCamera.setViewSize(1.5f);

    _gizmoWorld->eachCoreComponentEntity<ecs::GizmoComponent>([&](ecs::Entity entity, ecs::GizmoComponent&) {
        _gizmoEntity = entity;
    });
}

void Scene::prepareForDraw(gfx::RenderCallContext renderCallContext) {
    ZoneScopedN("DrawableScene::prepareForDraw");
    _renderCallContext = renderCallContext;
    scene::SceneUBO::CameraUBOs cameraUBOs{
        .mainCamera = _mainCamera.getUniformBufferObject(0),
        .sunLightCamera = _sunLight.camera().getUniformBufferObject(0),
        .agentCamera = _agentCamera.getUniformBufferObject(0),
        .gizmoCamera = _gizmoCamera.getUniformBufferObject(0),
    };
    scene::SceneUBO::LightsInfo lightsInfo{
        .lights = {_sunLight},
        .shadowMapIndex = renderCallContext.shadowMapIndex,
    };
    _sceneUBO->update(renderCallContext.currentFrame, cameraUBOs, lightsInfo);
}

void Scene::update(gfx::SceneUpdateContext sceneUpdateContext) {
    if (!_world) {
        _logger.warning("ecs world is not set!");
        return;
    }
    _sceneUpdateContext = sceneUpdateContext;
    _drawAssembler->updateTransforms(*_world);

    auto viewMatrix = _gizmoCamera.viewMatrix();
    auto projectionMatrix = _gizmoCamera.projectionMatrix();
    auto viewProjectionMatrix = projectionMatrix * viewMatrix;

    auto gizmoTransform = _gizmoWorld->getCoreComponentFor<ecs::WorldTransformComponent>(_gizmoEntity);
    if (gizmoTransform) {
        auto mvpMatrix = math::TransformMatrixHandle(viewProjectionMatrix);
        gizmoTransform->modelMatrix = mvpMatrix.getModelMatrix();
        gizmoTransform->normalMatrix = mvpMatrix.getNormalMatrix();
    }
}

void Scene::resize() {
    auto swapchainExtent = _windowController.get().getWindow(0)->vkWindow()->swapchain()->swapchainExtent;
    _mainCamera.setViewPortSize(vax::math::SizeUI(swapchainExtent));
    _sunLight.camera().setViewPortSize(vax::math::SizeUI(swapchainExtent));
}

uint32_t Scene::_frameUniformStride() const noexcept {
    return static_cast<uint32_t>(_vkEngine.get().device->minUniformBufferOffsetAlignment<UniformBufferObject>());
}

void Scene::_bindIndexBuffer(const DrawContext& drawContext) const noexcept {
    vkCmdBindIndexBuffer(
        drawContext.commandBuffer.vkCommandBuffer,
        _resourceManager.get().meshManager().globalIndexBuffer(0).vkBuffer(),
        0,
        VK_INDEX_TYPE_UINT32
    );
}

void Scene::_bindCameraUBOSlot(const DrawContext& drawContext, scene::SceneUBO::CameraUBOSlot slot) const noexcept {
    auto& pipelineManager = *_vkEngine.get().pipelineManager;
    VkDescriptorSet uboDescriptorSet = pipelineManager.uboDescriptorSet(drawContext.currentFrame);
    uint32_t dynamicOffset = static_cast<uint32_t>(slot) * _frameUniformStride();
    vkCmdBindDescriptorSets(
        drawContext.commandBuffer.vkCommandBuffer,
        VK_PIPELINE_BIND_POINT_GRAPHICS,
        pipelineManager.pipelineLayout(),
        UBO_SET_INDEX,
        1,
        &uboDescriptorSet,
        1,
        &dynamicOffset
    );
}

void Scene::draw(const DrawContext& drawContext, scene::SceneUBO::CameraUBOSlot cameraSlot) {
    auto drawRange = _indirectDrawController->getDrawRange("scene");
    if (!drawRange) {
        return;
    }
    _bindIndexBuffer(drawContext);
    _bindCameraUBOSlot(drawContext, cameraSlot);

    PBRPushConstants pushConstants{
        .vertices = _resourceManager.get().meshManager().globalVertexBuffer(0).first,
        .instances = _resourceManager.get().ssboManager().instanceBuffer(drawContext.currentFrame).first,
        .drawData = _indirectDrawController->perDrawDataHandle(drawContext.currentFrame),
        .materials = _resourceManager.get().materialManager().materialBuffer().first,
        .environmentMaps = _resourceManager.get().environmentMap().environmentMapBufferResource()->first,
        .drawIndexOffset = drawRange->start,
    };
    vkCmdPushConstants(
        drawContext.commandBuffer.vkCommandBuffer,
        _vkEngine.get().pipelineManager->pipelineLayout(),
        VK_SHADER_STAGE_ALL,
        0,
        sizeof(pushConstants),
        &pushConstants
    );
    _indirectDrawController->drawRange(drawContext.commandBuffer, drawContext.currentFrame, "scene");
}

void Scene::drawShadow(const DrawContext& drawContext) {
    auto drawRange = _indirectDrawController->getDrawRange("scene");
    if (!drawRange) {
        return;
    }
    _bindIndexBuffer(drawContext);
    _bindCameraUBOSlot(drawContext, scene::SceneUBO::CameraUBOSlot::SUN_LIGHT_CAMERA);

    BasePushConstants pushConstants{
        .vertices = _resourceManager.get().meshManager().globalVertexBuffer(0).first,
        .instances = _resourceManager.get().ssboManager().instanceBuffer(drawContext.currentFrame).first,
        .drawData = _indirectDrawController->perDrawDataHandle(drawContext.currentFrame),
        .drawIndexOffset = drawRange->start,
    };
    vkCmdPushConstants(
        drawContext.commandBuffer.vkCommandBuffer,
        _vkEngine.get().pipelineManager->pipelineLayout(),
        VK_SHADER_STAGE_ALL,
        0,
        sizeof(pushConstants),
        &pushConstants
    );
    _indirectDrawController->drawRange(drawContext.commandBuffer, drawContext.currentFrame, "scene");
}

void Scene::drawBackground(const DrawContext& drawContext) {
    vkCmdDraw(drawContext.commandBuffer.vkCommandBuffer, 3, 1, 0, 0);
}

void Scene::drawGizmo(const DrawContext& drawContext) {
    if (!_descriptor->shouldDrawGizmo)
        return;
    auto drawRange = _indirectDrawController->getDrawRange("gizmo");
    if (!drawRange) {
        return;
    }
    _bindIndexBuffer(drawContext);

    SimplePushConstants pushConstants{
        .vertices = _resourceManager.get().meshManager().globalVertexBuffer(0).first,
        .instances = _resourceManager.get().ssboManager().instanceBuffer(drawContext.currentFrame).first,
        .drawData = _indirectDrawController->perDrawDataHandle(drawContext.currentFrame),
        .materials = _resourceManager.get().materialManager().materialBuffer().first,
        .drawIndexOffset = drawRange->start,
    };
    vkCmdPushConstants(
        drawContext.commandBuffer.vkCommandBuffer,
        _vkEngine.get().pipelineManager->pipelineLayout(),
        VK_SHADER_STAGE_ALL,
        0,
        sizeof(pushConstants),
        &pushConstants
    );
    _indirectDrawController->drawRange(drawContext.commandBuffer, drawContext.currentFrame, "gizmo");
}

void Scene::onMouseMove(const app::MouseMoveValue& value) {
    _mainCamera.rotateBy(value.delta);
    _gizmoCamera.rotateBy(value.delta);
}

void Scene::onMouseWheel(float delta) { _mainCamera.zoomBy(0.1f * delta); }

void Scene::onKeyEvent(const app::KeyEvent& keyEvent) {}

void Scene::beginDrawing(CommandBuffer& commandBuffer, uint32_t frameIndex) {
    if (!_world) {
        _logger.warning("ecs world is not set!");
        return;
    }
    _indirectDrawController->prepareForDraw(frameIndex);

    uint32_t instanceCursor = 0;
    _indirectDrawController->addDrawRange("scene", [&]() {
        instanceCursor = _drawAssembler->assemble(*_world, *_indirectDrawController, frameIndex, instanceCursor);
    });

    if (_descriptor->shouldDrawGizmo) {
        _indirectDrawController->addDrawRange("gizmo", [&]() {
            instanceCursor =
                _drawAssembler->assemble(*_gizmoWorld, *_indirectDrawController, frameIndex, instanceCursor);
        });
    }

    _indirectDrawController->submitCommands(frameIndex);
}