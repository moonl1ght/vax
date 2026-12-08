#include "bodyStorage.h"

using namespace vax;
using namespace vax::physics;

void BodyStorage::addDynamicBody(const DynamicBody& dynamicBody) noexcept { _dynamicBodies.push_back(dynamicBody); }

void BodyStorage::addStaticBody(const StaticBody& staticBody) noexcept { _staticBodies.push_back(staticBody); }

void BodyStorage::clear() noexcept {
    _dynamicBodies.clear();
    _dynamicShapeSet = DynamicShapeSet();
    _staticBodies.clear();
    _staticShapeSet = StaticShapeSet();
}