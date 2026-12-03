#include "editorScene.h"

using namespace vax::scene;

void EditorScene::resize(const math::SizeUI& swapchainExtent) noexcept {
    _mainCamera.setViewPortSize(swapchainExtent);
}

void EditorScene::update(const scene::SceneUpdateContext& sceneUpdateContext) noexcept {
    ZoneScopedN("EditorScene::update");
    scene::SceneUBO::CameraUBOs cameraUBOs{
        .mainCamera = _mainCamera.getUniformBufferObject(0),
        .sunLightCamera = {},
        .agentCamera = {},
        .gizmoCamera = _gizmo->getCamera().getUniformBufferObject(0),
    };
    scene::SceneUBO::LightsInfo lightsInfo{
        .lights = {},
        .shadowMapIndex = sceneUpdateContext.shadowMapIndex,
    };
    _sceneUBO->update(sceneUpdateContext.currentFrame, cameraUBOs, lightsInfo);
}

void EditorScene::updateMainCamera(const EditorCameraUpdateContext& editorCameraUpdateContext) noexcept {
    switch (editorCameraUpdateContext.action) {
    case EditorCameraUpdateContext::Action::ROTATE:
        _gizmo->getCamera().rotateBy(editorCameraUpdateContext.rotateBy);
        _mainCamera.rotateBy(editorCameraUpdateContext.rotateBy);
        break;
    case EditorCameraUpdateContext::Action::ZOOM:
        _mainCamera.zoomBy(editorCameraUpdateContext.zoomBy);
        break;
    case EditorCameraUpdateContext::Action::ALL_ACTIONS:
        _gizmo->getCamera().rotateBy(editorCameraUpdateContext.rotateBy);
        _mainCamera.rotateBy(editorCameraUpdateContext.rotateBy);
        _mainCamera.zoomBy(editorCameraUpdateContext.zoomBy);
        break;
    default:
        _logger.error("Invalid editor camera update context action!");
        break;
    }
}