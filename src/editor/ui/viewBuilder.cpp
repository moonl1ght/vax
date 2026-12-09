#include "viewBuilder.h"
#include "editorRenderer.h"
#include "inputController.h"
#include "mainView.h"
#include "paths.h"
#include "renderEngine.h"
#include "sceneLoader.h"

using namespace vax;
using namespace vax::editor;

std::unique_ptr<MainView> ViewBuilder::buildMainView() { return std::make_unique<MainView>(_editorRenderer.get()); }

std::unique_ptr<editor::EditorView> ViewBuilder::buildEditorView(const std::string& projectPath) {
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
        _editorRenderer.get(), std::move(editorController), projectPath
    );
    editorView->linkRenderEngine(&_renderEngine.get());
    return editorView;
}