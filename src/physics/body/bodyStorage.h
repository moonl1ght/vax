#pragma once

#include "body.h"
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

    void
    addDynamicSphere(const SphereShape& sphereShape, const Material& material, const DynamicBody& dynamicBody) noexcept;

    void addStaticBody(const StaticBody& staticBody) noexcept;

    void addStaticPlane(const PlaneShape& planeShape, const Material& material, const StaticBody& staticBody) noexcept;

    void
    addStaticSphere(const SphereShape& sphereShape, const Material& material, const StaticBody& staticBody) noexcept;

    const std::vector<DynamicBody>& getDynamicBodies() const noexcept { return _dynamicBodies; }

    std::vector<DynamicBody>& getDynamicBodies() noexcept { return _dynamicBodies; }

    const std::vector<StaticBody>& getStaticBodies() const noexcept { return _staticBodies; }

    const DynamicShapeSet& getDynamicShapeSet() const noexcept { return _dynamicShapeSet; }

    const StaticShapeSet& getStaticShapeSet() const noexcept { return _staticShapeSet; }

    void clear() noexcept;

  private:
    std::vector<DynamicBody> _dynamicBodies;
    DynamicShapeSet _dynamicShapeSet;
    std::vector<StaticBody> _staticBodies;
    StaticShapeSet _staticShapeSet;
};

} // namespace vax::physics