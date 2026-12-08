#include "xpbdSolver.h"
#include "contactBody.h"

using namespace vax::physics;

void XPBDSolver::solve(BodyStorage& bodyStorage, std::vector<ContactConstraint>& contacts, float dt) {
    for (size_t i = 0; i < contacts.size(); ++i) {
        auto& contact = contacts[i];
        physics::ContactBody firstBody(
            bodyStorage,
            contact.bodies.first.index,
            contact.staticBodyIndex == static_cast<uint32_t>(ContactConstraint::StaticBodyIndex::First)
        );
        physics::ContactBody secondBody(
            bodyStorage,
            contact.bodies.second.index,
            contact.staticBodyIndex == static_cast<uint32_t>(ContactConstraint::StaticBodyIndex::Second)
        );

        const float firstMassInverse = firstBody.invMass();
        const float secondMassInverse = secondBody.invMass();
        const float inverseMassSum = firstMassInverse + secondMassInverse;
        if (inverseMassSum <= _epsilon) [[unlikely]] {
            continue;
        }

        const glm::vec3& normal = contact.normalFromFirstToSecond;

        const glm::vec3 pointOnFirstBody = firstBody.position() + contact.bodies.first.localPoint;
        const glm::vec3 pointOnSecondBody = secondBody.position() + contact.bodies.second.localPoint;
        const float d = glm::dot(pointOnFirstBody - pointOnSecondBody, normal);
        if (d <= 0.0f) {
            continue;
        }
        const float alphaTilde = contact.compliance / (dt * dt);
        const float dLambda = (d - alphaTilde * contact.lambdaNormal) / (inverseMassSum + alphaTilde);
        contact.lambdaNormal += dLambda;
        firstBody.move(-normal * (dLambda * firstMassInverse));
        secondBody.move(normal * (dLambda * secondMassInverse));

        const glm::vec3 dp = (firstBody.position() - firstBody.previousPosition()) -
                             (secondBody.position() - secondBody.previousPosition());
        const glm::vec3 dpT = dp - normal * glm::dot(dp, normal);
        const float dpTLen = glm::length(dpT);
        const float lambdaT = dpTLen / inverseMassSum;
        if (dpTLen > _epsilon && lambdaT < contact.staticFriction * contact.lambdaNormal) {
            firstBody.move(-dpT * (firstMassInverse / inverseMassSum));
            secondBody.move(dpT * (secondMassInverse / inverseMassSum));
            contact.lambdaTangent += lambdaT;
        }
    }
}

void XPBDSolver::solveVelocities(
    BodyStorage& bodyStorage, const std::vector<ContactConstraint>& contacts, const glm::vec3& gravity, float dt
) {
    const float restitutionThreshold = 2.0f * glm::length(gravity) * dt;

    for (size_t i = 0; i < contacts.size(); ++i) {
        const auto& contact = contacts[i];
        if (contact.lambdaNormal <= 0.0f)
            continue;

        physics::ContactBody firstBody(
            bodyStorage,
            contact.bodies.first.index,
            contact.staticBodyIndex == static_cast<uint32_t>(ContactConstraint::StaticBodyIndex::First)
        );
        physics::ContactBody secondBody(
            bodyStorage,
            contact.bodies.second.index,
            contact.staticBodyIndex == static_cast<uint32_t>(ContactConstraint::StaticBodyIndex::Second)
        );

        const float firstMassInverse = firstBody.invMass();
        const float secondMassInverse = secondBody.invMass();
        const float inverseMassSum = firstMassInverse + secondMassInverse;
        if (inverseMassSum <= _epsilon)
            continue;

        const glm::vec3& normal = contact.normalFromFirstToSecond;
        const glm::vec3 deltaVelocity = firstBody.velocity() - secondBody.velocity();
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

        firstBody.addVelocity(dv * (firstMassInverse / inverseMassSum));
        secondBody.addVelocity(-dv * (secondMassInverse / inverseMassSum));
    }
}
