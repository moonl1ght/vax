#include "bodyStorage.h"

using namespace vax;
using namespace vax::physics;

void BodyStorage::addDynamicBody(const DynamicBody& dynamicBody) noexcept { _dynamicBodies.push_back(dynamicBody); }

void BodyStorage::addDynamicSphere(
    const SphereShape& sphereShape, const Material& material, const DynamicBody& dynamicBody
) noexcept {
    auto& sphereShapeArray = std::get<ShapeArray<SphereShape>>(_dynamicShapeSet);
    sphereShapeArray.addShape(sphereShape, material, _dynamicBodies.size());
    _dynamicBodies.push_back(dynamicBody);
}

void BodyStorage::addStaticBody(const StaticBody& staticBody) noexcept { _staticBodies.push_back(staticBody); }

void BodyStorage::addStaticPlane(
    const PlaneShape& planeShape, const Material& material, const StaticBody& staticBody
) noexcept {
    auto& planeShapeArray = std::get<ShapeArray<PlaneShape>>(_staticShapeSet);
    planeShapeArray.addShape(planeShape, material, _staticBodies.size());
    _staticBodies.push_back(staticBody);
}

void BodyStorage::addStaticSphere(
    const SphereShape& sphereShape, const Material& material, const StaticBody& staticBody
) noexcept {
    auto& sphereShapeArray = std::get<ShapeArray<SphereShape>>(_staticShapeSet);
    sphereShapeArray.addShape(sphereShape, material, _staticBodies.size());
    _staticBodies.push_back(staticBody);
}

void BodyStorage::clear() noexcept {
    _dynamicBodies.clear();
    _dynamicShapeSet = DynamicShapeSet();
    _staticBodies.clear();
    _staticShapeSet = StaticShapeSet();
}