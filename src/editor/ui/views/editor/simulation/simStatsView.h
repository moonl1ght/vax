#pragma once

#include "editorRenderer_old.h"
#include "simulationEngine.h"
#include "view.h"
#include <functional>

namespace vax::editor {
class SimStatsView final : public View {
  public:
    SimStatsView(
        vax::gfx::EditorRenderer_old& editorRenderer,
        vax::gfx::EditorRenderer* editorRenderer_new,
        sim::SimulationEngine& simulationEngine
    )
        : View(editorRenderer, editorRenderer_new)
        , _simulationEngine(simulationEngine) {}

    ~SimStatsView() override = default;

    SimStatsView(const SimStatsView& other) = delete;
    SimStatsView(SimStatsView&& other) noexcept = delete;
    SimStatsView& operator=(const SimStatsView& other) = delete;
    SimStatsView& operator=(SimStatsView&& other) noexcept = delete;

    void updateUI(const vax::time::FrameTime& frameTime) override;

    bool isShown() const noexcept { return _isShown; }

    void setShown(bool isShown) noexcept { _isShown = isShown; }

  private:
    std::reference_wrapper<sim::SimulationEngine> _simulationEngine;

    bool _isShown = false;

    void _showContents();
};
} // namespace vax::editor
