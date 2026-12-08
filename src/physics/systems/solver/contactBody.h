#pragma once

#include "body.h"
#include "bodyStorage.h"

namespace vax::physics {

class ContactBody final {
  public:
    ContactBody(BodyStorage& bodyStorage, uint32_t index, bool isStatic) noexcept {
        if (isStatic) {
            _static = &bodyStorage.getStaticBodies()[index];
        } else {
            _dynamic = &bodyStorage.getDynamicBodies()[index];
        }
    }

    float invMass() const noexcept { return _dynamic ? _dynamic->invMass : 0.0f; }

    const glm::vec3& position() const noexcept { return _dynamic ? _dynamic->position : _static->position; }

    const glm::vec3& previousPosition() const noexcept {
        return _dynamic ? _dynamic->previousPosition : _static->position;
    }

    const glm::quat& orientation() const noexcept { return _dynamic ? _dynamic->orientation : _static->orientation; }

    const glm::quat& previousOrientation() const noexcept {
        return _dynamic ? _dynamic->previousOrientation : _static->orientation;
    }

    glm::vec3 velocity() const noexcept { return _dynamic ? _dynamic->velocity : glm::vec3(0.0f); }

    glm::vec3 angularVelocity() const noexcept { return _dynamic ? _dynamic->angularVelocity : glm::vec3(0.0f); }

    glm::vec3 arm(const glm::vec3& localPoint) const noexcept { return orientation() * localPoint; }

    glm::vec3 previousArm(const glm::vec3& localPoint) const noexcept { return previousOrientation() * localPoint; }

    glm::vec3 pointVelocity(const glm::vec3& r) const noexcept { return velocity() + glm::cross(angularVelocity(), r); }

    glm::vec3 applyInvInertia(const glm::vec3& v) const noexcept {
        if (!_dynamic) {
            return glm::vec3(0.0f);
        }
        const glm::quat& q = _dynamic->orientation;
        return q * (_dynamic->invInertiaLocal * (glm::conjugate(q) * v));
    }

    float generalizedInvMass(const glm::vec3& r, const glm::vec3& n) const noexcept {
        if (!_dynamic) {
            return 0.0f;
        }
        const glm::vec3 rn = glm::cross(r, n);
        return _dynamic->invMass + glm::dot(rn, applyInvInertia(rn));
    }

    void applyPositionCorrection(const glm::vec3& p, const glm::vec3& r) noexcept {
        if (!_dynamic) {
            return;
        }
        _dynamic->position += p * _dynamic->invMass;
        const glm::vec3 dTheta = applyInvInertia(glm::cross(r, p));
        const glm::quat dq(0.0f, dTheta.x, dTheta.y, dTheta.z);
        _dynamic->orientation = glm::normalize(_dynamic->orientation + 0.5f * (dq * _dynamic->orientation));
    }

    void applyVelocityImpulse(const glm::vec3& p, const glm::vec3& r) noexcept {
        if (!_dynamic) {
            return;
        }
        _dynamic->velocity += p * _dynamic->invMass;
        _dynamic->angularVelocity += applyInvInertia(glm::cross(r, p));
    }

  private:
    DynamicBody* _dynamic = nullptr;
    const StaticBody* _static = nullptr;
};

} // namespace vax::physics
