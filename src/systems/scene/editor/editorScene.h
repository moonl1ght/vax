#pragma once

#include "camera.h"
#include "gizmo.h"
#include "logger.h"
#include "sceneSnapshot.h"
#include "sceneUBO.h"
#include "sceneUpdateContext.h"

namespace vax::scene {

class EditorScene final {
  public:
    explicit EditorScene(
        std::unique_ptr<Gizmo> gizmo, std::unique_ptr<scene::SceneUBO> sceneUBO, gfx::Camera mainCamera
    ) noexcept
        : _gizmo(std::move(gizmo))
        , _sceneUBO(std::move(sceneUBO))
        , _mainCamera(std::move(mainCamera)) {}

    ~EditorScene() = default;

    EditorScene(const EditorScene&) = delete;
    EditorScene(EditorScene&&) noexcept = delete;
    EditorScene& operator=(const EditorScene&) = delete;
    EditorScene& operator=(EditorScene&&) noexcept = delete;

    void resize(const math::SizeUI& swapchainExtent) noexcept;

    void update(const scene::SceneUpdateContext& sceneUpdateCtontext) noexcept;

    void updateMainCamera(const EditorCameraUpdateContext& editorCameraUpdateContext) noexcept;

    const Gizmo& getGizmo() const noexcept { return *_gizmo; }

    Gizmo& getGizmo() noexcept { return *_gizmo; }

    void setSimulationSceneSnapshot(const scene::SceneSnapshot* simulationSceneSnapshot) noexcept {
        _simulationSceneSnapshot = simulationSceneSnapshot;
    }

    const scene::SceneSnapshot* getSimulationSceneSnapshot() const noexcept { return _simulationSceneSnapshot; }

    const gfx::Camera& getMainCamera() const noexcept { return _mainCamera; }

  private:
    dev::Logger _logger = dev::Logger("EditorScene");

    std::unique_ptr<Gizmo> _gizmo;
    std::unique_ptr<scene::SceneUBO> _sceneUBO;

    const scene::SceneSnapshot* _simulationSceneSnapshot;

    gfx::Camera _mainCamera;
};

} // namespace vax::scene