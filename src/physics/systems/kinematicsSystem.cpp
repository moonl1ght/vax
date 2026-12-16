#include "kinematicsSystem.h"

using namespace vax::physics;

void KinematicsSystem::setGravity(glm::vec3 gravity) noexcept { _gravity = gravity; }

void KinematicsSystem::step(BodyStorage& bodyStorage, float deltaTime) noexcept {
    for (size_t i = 0; i < bodyStorage.getDynamicBodies().size(); ++i) {
        auto& body = bodyStorage.getDynamicBodies()[i];
        body.velocity += _gravity * deltaTime;
        body.velocity *= std::exp(-body.linearDamping * deltaTime);

        const bool slow = glm::length(body.velocity) < _restLinearVelocity &&
                          glm::length(body.angularVelocity) < _restAngularVelocity;
        body.restTimer = slow ? body.restTimer + deltaTime : 0.0f;
        if (body.restTimer >= _restTime) {
            body.velocity = glm::vec3(0.0f);
            body.angularVelocity = glm::vec3(0.0f);
        }

        body.previousPosition = body.position;

        body.position += body.velocity * deltaTime;

        const glm::vec3& invInertia = body.invInertiaLocal;
        if (invInertia.x > 0.0f && invInertia.y > 0.0f && invInertia.z > 0.0f) {
            const glm::vec3 localOmega = glm::conjugate(body.orientation) * body.angularVelocity;
            const glm::vec3 gyroscopicTorque = -glm::cross(localOmega, localOmega / invInertia);
            body.angularVelocity = body.orientation * (localOmega + deltaTime * invInertia * gyroscopicTorque);
        }

        body.angularVelocity *= std::exp(-body.angularDamping * deltaTime);

        body.previousOrientation = body.orientation;

        const glm::vec3& omega = body.angularVelocity;
        const glm::quat omegaQuat(0.0f, omega.x, omega.y, omega.z);
        body.orientation = glm::normalize(body.orientation + 0.5f * deltaTime * (omegaQuat * body.orientation));

        body.predictedPosition = body.position;
        body.predictedOrientation = body.orientation;
    }
}

void KinematicsSystem::updateVelocities(BodyStorage& bodyStorage, float invDeltaTime) noexcept {
    for (size_t i = 0; i < bodyStorage.getDynamicBodies().size(); ++i) {
        auto& body = bodyStorage.getDynamicBodies()[i];
        body.velocity += (body.position - body.predictedPosition) * invDeltaTime;

        const glm::quat dq = body.orientation * glm::conjugate(body.predictedOrientation);
        const glm::vec3 deltaOmega = 2.0f * glm::vec3(dq.x, dq.y, dq.z) * invDeltaTime;
        body.angularVelocity += dq.w >= 0.0f ? deltaOmega : -deltaOmega;
    }
}
