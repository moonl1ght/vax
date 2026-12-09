// #pragma once

// #include "gwAgent.h"
// #include "gwSceneController.h"
// #include "gwenv.h"
// #include "inputController.h"
// #include "logger.h"
// #include "qlConfig.h"
// #include "rlenv.h"
// #include "tensor.h"
// #include "vaxMath.h"

// namespace vax::rl {
// class GridWorld final : public app::InputController::Observer,
//                         public vax::rl::Environment<GridWorld, State, MoveAction> {
//   public:
//     enum class BlockType : uint8_t {
//         FLOOR = 0,
//         WALL = 1,
//         FINISH = 2,
//         START = 3,
//         TRAP = 4,
//     };

//     explicit GridWorld(vax::rl::QLearningConfig qlConfig)
//         : _qlConfig(qlConfig) {};

//     ~GridWorld() {
//         if (_inputController) {
//             _inputController->removeObserver(this);
//         }
//     };

//     GridWorld(const GridWorld& other) = delete;
//     GridWorld& operator=(const GridWorld& other) = delete;
//     GridWorld(GridWorld&& other) noexcept = delete;
//     GridWorld& operator=(GridWorld&& other) noexcept = delete;

//     void reinitWorld();

//     void createRandomGrid();

//     void save(const std::string& folderPath);

//     bool load(const std::string& folderPath);

//     bool canMoveAgent(const vax::math::Position2DInt& newPosition) const;

//     void onMouseMove(const app::MouseMoveValue& value) {};

//     void onMouseWheel(float delta) {};

//     void onKeyEvent(const app::KeyEvent& keyEvent);

//     void linkSceneController(GWSceneController* sceneController);

//     void agentMoved();

//     const vax::math::Tensor& getGrid() const;

//     State resetImpl();

//     State getStateImpl() const;

//     vax::rl::StepResult stepImpl(MoveAction action);

//     const std::string& nameImpl() const { return _name; }

//     void setEvalModeImpl(vax::rl::EvalMode evalMode);

//     vax::rl::GWAgent& getAgent() { return _agent; }

//     void setFsLogger(std::shared_ptr<dev::FsLogger> fsLogger);

//     void startDemo(std::function<void()> onDone);

//     void changeAgentStartPosition();

//     void setInitialGrid(vax::math::Tensor&& grid);

//     const std::vector<vax::math::Position2DFloat>& getDrawableWorldPosition() const { return _drawableWorldPositions; }

//   private:
//     dev::Logger _logger = dev::Logger("GridWorld");
//     vax::rl::QLearningConfig _qlConfig;
//     std::string _name = "GridWorld";
//     vax::math::Tensor _grid;
//     vax::rl::GWAgent _agent = vax::rl::GWAgent(_qlConfig);
//     std::vector<vax::math::Position2DFloat> _drawableWorldPositions;
//     float _moveSpeed = 1.0f;
//     float _rotationSpeed = 0.5f;

//     GWSceneController* _sceneController;
//     vax::rl::EvalMode _evalMode = vax::rl::EvalMode::EVALUATION;

//     void _updateAgentPosition();
//     void _updateGridInstancesHighlight();
// };
// } // namespace vax::rl