#pragma once

#include "camera.h"
#include "entity.h"
#include "world.h"

namespace vax::scene {

class Gizmo final {
  public:
    explicit Gizmo(std::unique_ptr<ecs::World> world, ecs::Entity entity, gfx::Camera camera) noexcept
        : _world(std::move(world))
        , _entity(entity)
        , _camera(camera) {};

    ~Gizmo() = default;

    Gizmo(const Gizmo&) = delete;
    Gizmo(Gizmo&&) noexcept = delete;
    Gizmo& operator=(const Gizmo&) = delete;
    Gizmo& operator=(Gizmo&&) noexcept = delete;

    gfx::Camera& getCamera() noexcept { return _camera; }

    const gfx::Camera& getCamera() const noexcept { return _camera; }

    ecs::World& getWorld() noexcept { return *_world; }
  
    const ecs::World& getWorld() const noexcept { return *_world; }

  private:
    ecs::Entity _entity;
    gfx::Camera _camera = gfx::Camera();
    std::unique_ptr<ecs::World> _world = nullptr;
};

} // namespace vax::scene