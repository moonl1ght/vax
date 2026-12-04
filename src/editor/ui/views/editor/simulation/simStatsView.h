#pragma once

#include "debouncer.h"
#include "editorRenderer_old.h"
#include "simControls.h"
#include "simulationEngine.h"
#include "simulationStats.h"
#include "view.h"
#include <chrono>
#include <functional>

namespace vax::editor {
class SimStatsView final : public View {
  public:
    SimStatsView(
        vax::gfx::EditorRenderer_old& editorRenderer,
        vax::gfx::EditorRenderer* editorRenderer_new,
        sim::SimulationEngine& simulationEngine,
        SimControls& simControls
    )
        : View(editorRenderer, editorRenderer_new)
        , _simulationEngine(simulationEngine)
        , _simControls(simControls) {}

    ~SimStatsView() override = default;

    SimStatsView(const SimStatsView& other) = delete;
    SimStatsView(SimStatsView&& other) noexcept = delete;
    SimStatsView& operator=(const SimStatsView& other) = delete;
    SimStatsView& operator=(SimStatsView&& other) noexcept = delete;

    void updateUI(const vax::time::FrameTime& frameTime) override;

    bool isShown() const noexcept { return _isShown; }

    void setShown(bool isShown) noexcept { _isShown = isShown; }

  private:
    static constexpr std::chrono::milliseconds STATS_UPDATE_INTERVAL{250};

    std::reference_wrapper<sim::SimulationEngine> _simulationEngine;

    std::reference_wrapper<SimControls> _simControls;

    bool _isShown = false;

    core::Debouncer _statsDebouncer = core::Debouncer(STATS_UPDATE_INTERVAL);

    sim::SimulationStats _stats;

    void _showContents();

    void _showLoopMode() const;

    void _showFrameStats() const;

    void _showZones() const;
};
} // namespace vax::editor
