#include "renderPassGraphBuilder.h"
#include "barrierPass.h"
#include "finalblend.h"
#include "grid.h"
#include "imageBarrier.h"
#include "jfaPass.h"
#include "renderPass.h"
#include "simple.h"

using namespace vax::gfx;
using namespace vax::rhi;
using namespace vax;

std::unique_ptr<RenderPassGraph> RenderPassGraphBuilder::buildUIOnlyGraph(const gfx::RenderTarget& renderTarget) {
    auto swapchain = _windowController.get().getWindow(0)->vkWindow()->swapchain();

    auto startBarrierPass = std::make_unique<BarrierPass>("start_barrier_pass");
    startBarrierPass->addSwapchainTransition({
        .imageViews = swapchain->swapchainImages,
        .sourceGate = ImageBarrier::Gate::colorAttachmentDontCare(),
        .destinationGate = ImageBarrier::Gate::colorAttachmentWrite(),
    });

    auto uiPass = std::make_unique<RenderPass>(
        "ui_pass", _device.get(), "ui_pass", renderTarget.getRenderDestination("swapchain_ui_clear")
    );
    uiPass->setRenderArea(VkRect2D{.offset = {0, 0}, .extent = swapchain->swapchainExtent});
    auto uiStep = _renderSteps["ui"];
    uiPass->addStep(uiStep);

    auto endBarrierPass = std::make_unique<BarrierPass>("end_barrier_pass");
    endBarrierPass->addSwapchainTransition({
        .imageViews = swapchain->swapchainImages,
        .sourceGate = ImageBarrier::Gate::colorAttachmentWrite(),
        .destinationGate = ImageBarrier::Gate::presentSrcKHR(),
    });

    uiPass->next = std::move(endBarrierPass);
    startBarrierPass->next = std::move(uiPass);
    return std::make_unique<RenderPassGraph>(std::move(startBarrierPass));
}

std::unique_ptr<RenderPassGraph> RenderPassGraphBuilder::buildEditorSceneGraph(const gfx::RenderTarget& renderTarget) {
    auto swapchain = _windowController.get().getWindow(0)->vkWindow()->swapchain();
    auto sceneColorOffscreenTextures = renderTarget.getRenderDestination("scene_offscreen")->getColorTextures("color");
    auto sceneMaskOffscreenTextures = renderTarget.getRenderDestination("scene_offscreen")->getColorTextures("mask");
    auto sceneDepthOffscreenTextures = renderTarget.getRenderDestination("scene_offscreen")->getDepthTextures();
    auto gridOffscreenTextures = renderTarget.getRenderDestination("one_texture_offscreen")->getColorTextures("color");

    auto sceneBarrierPass = std::make_unique<BarrierPass>("scene_barrier_pass");
    sceneBarrierPass->addTextureTransition({
        .textures = sceneColorOffscreenTextures,
        .sourceGate = ImageBarrier::Gate::fragmentShaderDontCare(),
        .destinationGate = ImageBarrier::Gate::colorAttachmentWrite(),
        .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
    });
    sceneBarrierPass->addTextureTransition({
        .textures = sceneMaskOffscreenTextures,
        .sourceGate = ImageBarrier::Gate::fragmentShaderDontCare(),
        .destinationGate = ImageBarrier::Gate::colorAttachmentWrite(),
        .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
    });
    sceneBarrierPass->addTextureTransition({
        .textures = sceneDepthOffscreenTextures,
        .sourceGate = ImageBarrier::Gate::fragmentShaderDontCare(),
        .destinationGate = ImageBarrier::Gate::depthAttachmentReadWrite(),
        .aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT,
    });
    sceneBarrierPass->addTextureTransition({
        .textures = gridOffscreenTextures,
        .sourceGate = ImageBarrier::Gate::fragmentShaderDontCare(),
        .destinationGate = ImageBarrier::Gate::colorAttachmentWrite(),
        .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
    });

    auto mainPass = std::make_unique<RenderPass>(
        "main_pass", _device.get(), "main_pass", renderTarget.getRenderDestination("scene_offscreen")
    );
    mainPass->setRenderArea(VkRect2D{.offset = {0, 0}, .extent = swapchain->swapchainExtent});

    auto sceneEditorStep = _renderSteps["scene_pbr"];
    mainPass->addStep(std::move(sceneEditorStep));

    auto gizmoStep = _renderSteps["gizmo"];
    mainPass->addStep(std::move(gizmoStep));

    auto gridPass = std::make_unique<RenderPass>(
        "grid_pass", _device.get(), "grid_pass", renderTarget.getRenderDestination("one_texture_offscreen")
    );
    gridPass->setRenderArea(VkRect2D{.offset = {0, 0}, .extent = swapchain->swapchainExtent});
    gridPass->addStep(_renderSteps["grid"]);

    auto finalblendBarrierPass = std::make_unique<BarrierPass>("finalblend_barrier_pass");
    auto swapchainAttachment = renderTarget.getRenderDestination("swapchain")->getSwapchainAttachment();
    if (!swapchainAttachment) {
        _logger.error("Swapchain attachment not found!");
        return nullptr;
    }
    finalblendBarrierPass->addTextureTransition({
        .textures = sceneColorOffscreenTextures,
        .sourceGate = ImageBarrier::Gate::colorAttachmentWrite(),
        .destinationGate = ImageBarrier::Gate::fragmentShaderReadOnly(),
        .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
    });
    finalblendBarrierPass->addTextureTransition({
        .textures = sceneMaskOffscreenTextures,
        .sourceGate = ImageBarrier::Gate::colorAttachmentWrite(),
        .destinationGate = ImageBarrier::Gate::fragmentShaderReadOnly(),
        .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
    });
    finalblendBarrierPass->addTextureTransition({
        .textures = sceneDepthOffscreenTextures,
        .sourceGate = ImageBarrier::Gate::depthAttachmentWrite(),
        .destinationGate = ImageBarrier::Gate::depthFragmentShaderReadOnly(),
        .aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT,
    });
    finalblendBarrierPass->addSwapchainTransition({
        .imageViews = swapchainAttachment->swapchain->swapchainImages,
        .sourceGate = ImageBarrier::Gate::colorAttachmentDontCare(),
        .destinationGate = ImageBarrier::Gate::colorAttachmentWrite(),
    });
    finalblendBarrierPass->addTextureTransition({
        .textures = gridOffscreenTextures,
        .sourceGate = ImageBarrier::Gate::colorAttachmentWrite(),
        .destinationGate = ImageBarrier::Gate::fragmentShaderReadOnly(),
        .aspectMask = VK_IMAGE_ASPECT_COLOR_BIT,
    });

    auto finalblendPass = std::make_unique<RenderPass>(
        "finalblend_pass", _device.get(), "finalblend_pass", renderTarget.getRenderDestination("swapchain")
    );
    finalblendPass->setRenderArea(VkRect2D{.offset = {0, 0}, .extent = swapchain->swapchainExtent});
    auto finalblendStep = _renderSteps["finalblend"];
    finalblendPass->addStep(finalblendStep);

    auto uiBarrierPass = std::make_unique<BarrierPass>("ui_barrier_pass");
    uiBarrierPass->addSwapchainTransition({
        .imageViews = swapchainAttachment->swapchain->swapchainImages,
        .sourceGate = ImageBarrier::Gate::colorAttachmentWrite(),
        .destinationGate = ImageBarrier::Gate::colorAttachmentReadWrite(),
    });

    auto uiPass = std::make_unique<RenderPass>(
        "ui_pass", _device.get(), "ui_pass", renderTarget.getRenderDestination("swapchain_ui")
    );
    uiPass->setRenderArea(VkRect2D{.offset = {0, 0}, .extent = swapchain->swapchainExtent});
    uiPass->addStep(_renderSteps["ui"]);

    auto presentBarrierPass = std::make_unique<BarrierPass>("present_barrier_pass");
    presentBarrierPass->addSwapchainTransition({
        .imageViews = swapchainAttachment->swapchain->swapchainImages,
        .sourceGate = ImageBarrier::Gate::colorAttachmentWrite(),
        .destinationGate = ImageBarrier::Gate::presentSrcKHR(),
    });

    uiPass->next = std::move(presentBarrierPass);
    uiBarrierPass->next = std::move(uiPass);
    finalblendPass->next = std::move(uiBarrierPass);
    finalblendBarrierPass->next = std::move(finalblendPass);
    gridPass->next = std::move(finalblendBarrierPass);
    mainPass->next = std::move(gridPass);
    sceneBarrierPass->next = std::move(mainPass);

    return std::make_unique<RenderPassGraph>(std::move(sceneBarrierPass));
}

template <typename PushConstants>
void _pushConstants(
    vax::rhi::CommandBuffer& commandBuffer, const vax::rhi::PipelineManager& pipelineManager, const PushConstants& data
) {
    vkCmdPushConstants(
        commandBuffer.vkCommandBuffer, pipelineManager.pipelineLayout(), VK_SHADER_STAGE_ALL, 0, sizeof(data), &data
    );
}

void RenderPassGraphBuilder::prebuild(const gfx::RenderTarget& renderTarget) {
    _swapchainExtent = _windowController.get().getWindow(0)->vkWindow()->swapchain()->swapchainExtent;

    auto uiStep = std::make_unique<RenderStep>(_device.get(), _pipelineManager.get());
    uiStep->setDrawWork([&uiEngine =
                             _uiEngine.get()](const PassNode::RunPassContext& context, DrawContext& drawContext) {
        uiEngine.render(context.commandBuffer.vkCommandBuffer);
    });

    _renderSteps["ui"] = std::move(uiStep);

    auto finalblendStep = std::make_unique<RenderStep>(_device.get(), _pipelineManager.get());
    finalblendStep->setPipelineName("finalblend");
    finalblendStep->setDrawWork([&pipelineManager = _pipelineManager.get(), &resourceManager = _resourceManager.get()](
                                    const PassNode::RunPassContext& context, DrawContext& ctx
                                ) {
        const auto& sampler =
            resourceManager.samplerManager().getGlobalSampler(SamplerManager::GlobalSampler::PBRSampler);
        if (!sampler) {
            return;
        }
        FinalBlendPushConstants push{
            .inputTextureSampler = sampler->shaderHandle,
            .inputTexture = context.frameTextures.mainColor,
            .inputGridTexture = context.frameTextures.grid,
            .inputMask = context.frameTextures.mainMask,
            .inputDepth = context.frameTextures.mainDepth,
            .inputJFATexture = {},
            .instances =
                context.sceneDrawData ? context.sceneDrawData->handles().instances : StructuredBufferShaderHandle{},
        };
        _pushConstants(context.commandBuffer, pipelineManager, push);
        vkCmdDraw(context.commandBuffer.vkCommandBuffer, 3, 1, 0, 0);
    });

    _renderSteps["finalblend"] = std::move(finalblendStep);

    auto gridStep = std::make_unique<RenderStep>(_device.get(), _pipelineManager.get());
    gridStep->setPipelineName("grid");
    gridStep->setDrawWork([&](const PassNode::RunPassContext& context, DrawContext& ctx) {
        GridPushConstants push{
            .invViewProj = context.sceneDrawData->getCamera().getViewProjectionMatrixInverse(),
        };
        auto vkContext = context.sceneDrawData->vkContext();
        uint32_t dynamicOffset =
            static_cast<uint32_t>(scene::SceneUBO::CameraUBOSlot::MAIN_CAMERA) * vkContext.frameUniformStride;
        uint32_t offsetsCount = 1;
        vkCmdBindDescriptorSets(
            context.commandBuffer.vkCommandBuffer,
            VK_PIPELINE_BIND_POINT_GRAPHICS,
            vkContext.pipelineLayout,
            UBO_SET_INDEX,
            1,
            &vkContext.uboDescriptorSet,
            offsetsCount,
            &dynamicOffset
        );
        _pushConstants(context.commandBuffer, _pipelineManager.get(), push);
        vkCmdDraw(context.commandBuffer.vkCommandBuffer, 3, 1, 0, 0);
    });
    _renderSteps["grid"] = std::move(gridStep);

    auto gizmoStep = std::make_unique<RenderStep>(_device.get(), _pipelineManager.get());
    gizmoStep->setPipelineName("simple");
    gizmoStep->setDrawWork([&](const PassNode::RunPassContext& context, DrawContext& ctx) {
        constexpr uint32_t gizmoSize = 256;
        const auto x = static_cast<int32_t>(_swapchainExtent.width - gizmoSize);
        auto cmd = context.commandBuffer.vkCommandBuffer;

        VkViewport viewport{
            .x = static_cast<float>(x),
            .y = static_cast<float>(gizmoSize) + 50,
            .width = static_cast<float>(gizmoSize),
            .height = -static_cast<float>(gizmoSize),
            .minDepth = 0.0f,
            .maxDepth = 1.0f,
        };
        VkRect2D scissor{.offset = {x, 0}, .extent = {gizmoSize, gizmoSize}};
        vkCmdSetViewport(cmd, 0, 1, &viewport);
        vkCmdSetScissor(cmd, 0, 1, &scissor);

        VkClearAttachment clearDepth{
            .aspectMask = VK_IMAGE_ASPECT_DEPTH_BIT,
            .clearValue = {.depthStencil = {0.0f, 0}},
        };
        VkClearRect clearRect{.rect = scissor, .baseArrayLayer = 0, .layerCount = 1};
        vkCmdClearAttachments(cmd, 1, &clearDepth, 1, &clearRect);

        context.sceneDrawData->drawRange(
            ctx,
            "gizmo",
            scene::SceneUBO::CameraUBOSlot::GIZMO_CAMERA,
            [](const SceneDrawData::DrawRange& range, const SceneDrawData::Handles& handles) {
                return SimplePushConstants{
                    .vertices = handles.vertices,
                    .instances = handles.instances,
                    .drawData = handles.drawData,
                    .materials = handles.materials,
                    .drawIndexOffset = range.start,
                };
            }
        );
    });

    _renderSteps["gizmo"] = std::move(gizmoStep);

    auto sceneEditorStep = std::make_unique<RenderStep>(_device.get(), _pipelineManager.get());
    sceneEditorStep->setPipelineName("pbr");
    sceneEditorStep->setDrawWork([](const PassNode::RunPassContext& context, DrawContext& drawContext) {
        context.sceneDrawData->drawRange(
            drawContext,
            "scene",
            scene::SceneUBO::CameraUBOSlot::MAIN_CAMERA,
            [](const SceneDrawData::DrawRange& range, const SceneDrawData::Handles& handles) {
                return PBRPushConstants{
                    .vertices = handles.vertices,
                    .instances = handles.instances,
                    .drawData = handles.drawData,
                    .materials = handles.materials,
                    .environmentMaps = handles.environmentMaps,
                    .drawIndexOffset = range.start,
                };
            }
        );
    });
    _renderSteps["scene_pbr"] = std::move(sceneEditorStep);
}