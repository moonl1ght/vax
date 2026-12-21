#pragma once

#include "body.h"
#include "joint.h"
#include "shape.h"

namespace vax::physics {

class BodyStorage final {
  public:
    explicit BodyStorage() noexcept {};

    ~BodyStorage() = default;

    BodyStorage(const BodyStorage& other) = delete;
    BodyStorage(BodyStorage&& other) noexcept = delete;
    BodyStorage& operator=(const BodyStorage& other) = delete;
    BodyStorage& operator=(BodyStorage&& other) noexcept = delete;

    void addDynamicBody(const DynamicBody& dynamicBody) noexcept;

    template <typename T>
    void addDynamicShape(const T& shape, const Material& material, const DynamicBody& dynamicBody) noexcept {
        auto& shapeArray = std::get<ShapeArray<T>>(_dynamicShapeSet);
        shapeArray.addShape(shape, material, _dynamicBodies.size());
        _dynamicBodies.push_back(dynamicBody);
    }

    void addStaticBody(const StaticBody& staticBody) noexcept;

    template <typename T>
    void addStaticShape(const T& shape, const Material& material, const StaticBody& staticBody) noexcept {
        auto& shapeArray = std::get<ShapeArray<T>>(_staticShapeSet);
        shapeArray.addShape(shape, material, _staticBodies.size());
        _staticBodies.push_back(staticBody);
    }

    const std::vector<DynamicBody>& getDynamicBodies() const noexcept { return _dynamicBodies; }

    std::vector<DynamicBody>& getDynamicBodies() noexcept { return _dynamicBodies; }

    const std::vector<StaticBody>& getStaticBodies() const noexcept { return _staticBodies; }

    const DynamicShapeSet& getDynamicShapeSet() const noexcept { return _dynamicShapeSet; }

    const StaticShapeSet& getStaticShapeSet() const noexcept { return _staticShapeSet; }

    void addRevoluteJoint(const physics::RevoluteJoint& joint) noexcept { _revoluteJoints.push_back(joint); }

    std::vector<physics::RevoluteJoint>& getRevoluteJoints() noexcept { return _revoluteJoints; }

    const std::vector<physics::RevoluteJoint>& getRevoluteJoints() const noexcept { return _revoluteJoints; }

    bool areDynamicBodiesJointed(uint32_t first, uint32_t second) const noexcept;

    void clear() noexcept;

  private:
    std::vector<DynamicBody> _dynamicBodies;
    DynamicShapeSet _dynamicShapeSet;
    std::vector<StaticBody> _staticBodies;
    StaticShapeSet _staticShapeSet;

    std::vector<physics::RevoluteJoint> _revoluteJoints;
};

} // namespace vax::physics