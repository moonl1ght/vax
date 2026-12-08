#include "viewBuilder.h"
#include "editorRenderer.h"
#include "inputController.h"
#include "mainView.h"
#include "paths.h"
#include "physicsDemoMenu.h"
#include "renderEngine.h"
#include "sceneLoader.h"

using namespace vax;
using namespace vax::editor;

std::unique_ptr<MainView> ViewBuilder::buildMainView() { return std::make_unique<MainView>(_editorRenderer_old.get()); }

std::unique_ptr<GridWorldView> ViewBuilder::buildGridWorldView() {
    return std::make_unique<GridWorldView>(
        _windowController.get(), _editorRenderer_old.get(), _renderEngine.get(), _inputController.get()
    );
}

std::unique_ptr<PhysicsDemoMenuView> ViewBuilder::buildPhysicsDemoMenuView() {
    auto physicsDemoMenuView = std::make_unique<PhysicsDemoMenuView>(_editorRenderer_old.get());
    physicsDemoMenuView->linkRenderEngine(&_renderEngine.get());
    return physicsDemoMenuView;
}

std::unique_ptr<editor::EditorView> ViewBuilder::buildPhysicsSphereDemoView() {
    auto& renderEngine = _renderEngine.get();
    auto editorController = std::make_unique<EditorController>(
        _windowController.get(),
        renderEngine.getVkEngine(),
        *renderEngine.getVkEngine().pipelineManager,
        renderEngine.getResourceManager(),
        _mainThreadRunner.get(),
        _editorRenderer.get()
    );
    _inputController.get().addObserver(editorController.get());
    auto editorView = std::make_unique<editor::EditorView>(
        _editorRenderer_old.get(),
        &renderEngine.getEditorRenderer(),
        std::move(editorController),
        RES_PATH("scenes/physics_track_scene.json")
    );
    editorView->linkRenderEngine(&_renderEngine.get());
    return editorView;
}