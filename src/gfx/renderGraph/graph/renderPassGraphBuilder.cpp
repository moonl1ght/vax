#include "renderPassGraphBuilder.h"
#include "finalblend.h"
#include "jfaPass.h"
#include "renderPass.h"
#include "simple.h"

using namespace vax::gfx;
using namespace vax::rhi;
using namespace vax;

std::unique_ptr<RenderPassGraph> RenderPassGraphBuilder::buildUIOnlyGraph(const gfx::RenderTarget& renderTarget) {
    auto swapchain = _windowController.get().getWindow(0)->vkWindow()->swapchain();

    auto uiPass = std::make_unique<RenderPass>(
        "ui_pass", _device.get(), "ui_pass", renderTarget.getRenderDestination("swapchain_ui_clear")
    );
    uiPass->setRenderToSwapchain(true);
    uiPass->setRenderArea(VkRect2D{.offset = {0, 0}, .extent = swapchain->swapchainExtent});
    auto uiStep = _renderSteps["ui"];
    uiPass->addStep(uiStep);
    return std::make_unique<RenderPassGraph>(std::move(uiPass));
}

std::unique_ptr<RenderPassGraph> RenderPassGraphBuilder::buildEditorSceneGraph(const gfx::RenderTarget& renderTarget) {
    auto swapchain = _windowController.get().getWindow(0)->vkWindow()->swapchain();

    auto mainPass = std::make_unique<RenderPass>(
        "main_pass", _device.get(), "main_pass", renderTarget.getRenderDestination("scene_offscreen")
    );
    mainPass->setRenderArea(VkRect2D{.offset = {0, 0}, .extent = swapchain->swapchainExtent});

    auto sceneEditorStep = _renderSteps["scene_pbr"];
    mainPass->addStep(std::move(sceneEditorStep));

    auto gizmoStep = _renderSteps["gizmo"];
    mainPass->addStep(std::move(gizmoStep));

    auto finalblendPass = std::make_unique<RenderPass>(
        "finalblend_pass", _device.get(), "finalblend_pass", renderTarget.getRenderDestination("swapchain")
    );
    finalblendPass->setRenderToSwapchain(true);
    finalblendPass->setRenderArea(VkRect2D{.offset = {0, 0}, .extent = swapchain->swapchainExtent});
    auto finalblendStep = _renderSteps["finalblend"];
    finalblendPass->addStep(finalblendStep);

    auto uiPass = std::make_unique<RenderPass>(
        "ui_pass", _device.get(), "ui_pass", renderTarget.getRenderDestination("swapchain_ui")
    );
    uiPass->setRenderToSwapchain(true);
    uiPass->setWaitForPreviousColorWrites(true);
    uiPass->setRenderArea(VkRect2D{.offset = {0, 0}, .extent = swapchain->swapchainExtent});
    uiPass->addStep(_renderSteps["ui"]);

    finalblendPass->next = std::move(uiPass);
    mainPass->next = std::move(finalblendPass);

    return std::make_unique<RenderPassGraph>(std::move(mainPass));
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
    uiStep->setDrawWork([&uiEngine = _uiEngine.get()](RenderPass::RunPassInfo& runPassInfo, DrawContext& drawContext) {
        uiEngine.render(runPassInfo.commandBuffer.vkCommandBuffer);
    });

    _renderSteps["ui"] = std::move(uiStep);

    auto finalblendStep = std::make_unique<RenderStep>(_device.get(), _pipelineManager.get());
    finalblendStep->setPipelineName("finalblend");
    finalblendStep->setDrawWork([&pipelineManager = _pipelineManager.get(),
                                 &resourceManager =
                                     _resourceManager.get()](RenderPass::RunPassInfo& info, DrawContext& ctx) {
        const auto& sampler =
            resourceManager.samplerManager().getGlobalSampler(SamplerManager::GlobalSampler::PBRSampler);
        if (!sampler) {
            return;
        }
        FinalBlendPushConstants push{
            .inputTextureSampler = sampler->shaderHandle,
            .inputTexture = info.frameTextures.mainColor,
            .inputMask = info.frameTextures.mainMask,
            .inputDepth = info.frameTextures.mainDepth,
            .inputJFATexture = {},
            .instances = info.sceneDrawData ? info.sceneDrawData->handles().instances : StructuredBufferShaderHandle{},
        };
        _pushConstants(info.commandBuffer, pipelineManager, push);
        vkCmdDraw(info.commandBuffer.vkCommandBuffer, 3, 1, 0, 0);
    });

    _renderSteps["finalblend"] = std::move(finalblendStep);

    auto gizmoStep = std::make_unique<RenderStep>(_device.get(), _pipelineManager.get());
    gizmoStep->setPipelineName("simple");
    gizmoStep->setDrawWork([&](RenderPass::RunPassInfo& info, DrawContext& ctx) {
        constexpr uint32_t gizmoSize = 256;
        const auto x = static_cast<int32_t>(_swapchainExtent.width - gizmoSize);
        auto cmd = info.commandBuffer.vkCommandBuffer;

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

        info.sceneDrawData->drawRange(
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
    sceneEditorStep->setDrawWork([](RenderPass::RunPassInfo& info, DrawContext& context) {
        info.sceneDrawData->drawRange(
            context,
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