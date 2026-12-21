#include "xpbdSolver.h"
#include "contactBody.h"
#include "contactConstraintDetector.h"

using namespace vax::physics;

void XPBDSolver::solve(BodyStorage& bodyStorage, std::vector<ContactConstraint>& contacts, vax::real dt) noexcept {
    for (size_t i = 0; i < contacts.size(); ++i) {
        auto& contact = contacts[i];
        physics::ContactBody firstBody(
            bodyStorage,
            contact.bodies.first.index,
            contact.staticBodyIndex == static_cast<uint32_t>(ContactConstraintDetector::StaticBodyIndex::First)
        );
        physics::ContactBody secondBody(
            bodyStorage,
            contact.bodies.second.index,
            contact.staticBodyIndex == static_cast<uint32_t>(ContactConstraintDetector::StaticBodyIndex::Second)
        );

        const glm::vec3& normal = contact.normalFromFirstToSecond;
        const glm::vec3& firstLocalPoint = contact.bodies.first.localPoint;
        const glm::vec3& secondLocalPoint = contact.bodies.second.localPoint;

        glm::vec3 firstArm = firstBody.arm(firstLocalPoint);
        glm::vec3 secondArm = secondBody.arm(secondLocalPoint);
        const glm::vec3 pointOnFirstBody = firstBody.position() + firstArm;
        const glm::vec3 pointOnSecondBody = secondBody.position() + secondArm;
        const float d = glm::dot(pointOnFirstBody - pointOnSecondBody, normal);
        if (d <= 0.0f) {
            continue;
        }

        const float normalInvMass =
            firstBody.generalizedInvMass(firstArm, normal) + secondBody.generalizedInvMass(secondArm, normal);
        if (normalInvMass <= _epsilon) [[unlikely]] {
            continue;
        }

        const float alphaTilde = contact.compliance / (dt * dt);
        const float dLambda = (d - alphaTilde * contact.lambdaNormal) / (normalInvMass + alphaTilde);
        contact.lambdaNormal += dLambda;
        firstBody.applyPositionCorrection(-normal * dLambda, firstArm);
        secondBody.applyPositionCorrection(normal * dLambda, secondArm);

        firstArm = firstBody.arm(firstLocalPoint);
        secondArm = secondBody.arm(secondLocalPoint);
        const glm::vec3 firstPointDelta =
            (firstBody.position() + firstArm) - (firstBody.previousPosition() + firstBody.previousArm(firstLocalPoint));
        const glm::vec3 secondPointDelta = (secondBody.position() + secondArm) -
                                           (secondBody.previousPosition() + secondBody.previousArm(secondLocalPoint));
        const glm::vec3 dp = firstPointDelta - secondPointDelta;
        const glm::vec3 dpT = dp - normal * glm::dot(dp, normal);
        const float dpTLen = glm::length(dpT);
        if (dpTLen <= _epsilon) {
            continue;
        }
        const glm::vec3 tangent = dpT / dpTLen;
        const float tangentInvMass =
            firstBody.generalizedInvMass(firstArm, tangent) + secondBody.generalizedInvMass(secondArm, tangent);
        if (tangentInvMass <= _epsilon) [[unlikely]] {
            continue;
        }
        const float lambdaT = dpTLen / tangentInvMass;
        if (lambdaT < contact.staticFriction * contact.lambdaNormal) {
            firstBody.applyPositionCorrection(-tangent * lambdaT, firstArm);
            secondBody.applyPositionCorrection(tangent * lambdaT, secondArm);
            contact.lambdaTangent += lambdaT;
        }
    }
}

void XPBDSolver::solveVelocities(
    BodyStorage& bodyStorage, const std::vector<ContactConstraint>& contacts, const glm::vec3& gravity, vax::real dt
) noexcept {
    const float restitutionThreshold = 2.0f * glm::length(gravity) * dt;

    for (size_t i = 0; i < contacts.size(); ++i) {
        const auto& contact = contacts[i];
        if (contact.lambdaNormal <= 0.0f)
            continue;

        physics::ContactBody firstBody(
            bodyStorage,
            contact.bodies.first.index,
            contact.staticBodyIndex == static_cast<uint32_t>(ContactConstraintDetector::StaticBodyIndex::First)
        );
        physics::ContactBody secondBody(
            bodyStorage,
            contact.bodies.second.index,
            contact.staticBodyIndex == static_cast<uint32_t>(ContactConstraintDetector::StaticBodyIndex::Second)
        );

        const glm::vec3& normal = contact.normalFromFirstToSecond;
        const glm::vec3 firstArm = firstBody.arm(contact.bodies.first.localPoint);
        const glm::vec3 secondArm = secondBody.arm(contact.bodies.second.localPoint);

        const glm::vec3 deltaVelocity = firstBody.pointVelocity(firstArm) - secondBody.pointVelocity(secondArm);
        const float vn = glm::dot(deltaVelocity, normal);
        const glm::vec3 vt = deltaVelocity - normal * vn;
        const float vtLen = glm::length(vt);

        glm::vec3 dv(0.0f);

        if (vtLen > _epsilon) {
            dv -= vt * (std::min(contact.dynamicFriction * contact.lambdaNormal / dt, vtLen) / vtLen);
        }

        const float e = std::abs(contact.normalVelocityBefore) <= restitutionThreshold ? 0.0f : contact.restitution;
        const float vnTarget = -e * std::max(contact.normalVelocityBefore, 0.0f);
        dv += normal * (vnTarget - vn);

        const float dvLen = glm::length(dv);
        if (dvLen <= _epsilon) {
            continue;
        }
        const glm::vec3 direction = dv / dvLen;
        const float invMass =
            firstBody.generalizedInvMass(firstArm, direction) + secondBody.generalizedInvMass(secondArm, direction);
        if (invMass <= _epsilon) [[unlikely]] {
            continue;
        }
        const glm::vec3 impulse = dv / invMass;
        firstBody.applyVelocityImpulse(impulse, firstArm);
        secondBody.applyVelocityImpulse(-impulse, secondArm);
    }
}

void XPBDSolver::solveJoints(BodyStorage& bodyStorage) noexcept {
    for (const auto& joint : bodyStorage.getRevoluteJoints()) {
        physics::ContactBody parent(bodyStorage, joint.parentBodyIndex, joint.isParentStatic);
        physics::ContactBody child(bodyStorage, joint.childBodyIndex, false);

        const vax::vec3 parentAxis = parent.orientation() * joint.parentAxis;
        const vax::vec3 childAxis = child.orientation() * joint.childAxis;
        const vax::vec3 axisError = glm::cross(parentAxis, childAxis);
        const vax::real angle = glm::length(axisError);
        if (angle > _epsilon) {
            const vax::vec3 n = axisError / angle;
            const vax::real invMass = glm::dot(n, parent.applyInvInertia(n) + child.applyInvInertia(n));
            const vax::vec3 p = n * (angle / invMass);
            parent.applyAngularCorrection(p);
            child.applyAngularCorrection(-p);
        }

        const vax::vec3 parentArm = parent.arm(joint.parentAnchor);
        const vax::vec3 childArm = child.arm(joint.childAnchor);
        const vax::vec3 anchorError = (parent.position() + parentArm) - (child.position() + childArm);
        const vax::real distance = glm::length(anchorError);
        if (distance > _epsilon) {
            const vax::vec3 n = anchorError / distance;
            const vax::real invMass = parent.generalizedInvMass(parentArm, n) + child.generalizedInvMass(childArm, n);
            const vax::vec3 p = n * (distance / invMass);
            parent.applyPositionCorrection(-p, parentArm);
            child.applyPositionCorrection(p, childArm);
        }
    }
}

void XPBDSolver::solveJointMotors(BodyStorage& bodyStorage, vax::real dt) noexcept {
    for (const auto& joint : bodyStorage.getRevoluteJoints()) {
        if (joint.maxTorque <= 0.0f) {
            continue;
        }
        physics::ContactBody parent(bodyStorage, joint.parentBodyIndex, joint.isParentStatic);
        physics::ContactBody child(bodyStorage, joint.childBodyIndex, false);

        const vax::vec3 axis = parent.orientation() * joint.parentAxis;
        const vax::real speed = glm::dot(child.angularVelocity() - parent.angularVelocity(), axis);
        const vax::real invMass = glm::dot(axis, parent.applyInvInertia(axis) + child.applyInvInertia(axis));
        const vax::real maxImpulse = joint.maxTorque * dt;
        const vax::real impulse = glm::clamp((joint.targetSpeed - speed) / invMass, -maxImpulse, maxImpulse);
        child.applyAngularImpulse(axis * impulse);
        parent.applyAngularImpulse(-axis * impulse);
    }
}
