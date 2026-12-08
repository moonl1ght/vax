#pragma once

#include "body.h"
#include "bodyStorage.h"

namespace vax::physics {

class ContactBody final {
  public:
    ContactBody(BodyStorage& bodyStorage, uint32_t index, bool isStatic) noexcept {
        if (isStatic) {
            _staticPosition = bodyStorage.getStaticBodies()[index].position;
        } else {
            _dynamic = &bodyStorage.getDynamicBodies()[index];
        }
    }

    float invMass() const noexcept { return _dynamic ? _dynamic->invMass : 0.0f; }

    const glm::vec3& position() const noexcept { return _dynamic ? _dynamic->position : _staticPosition; }

    const glm::vec3& previousPosition() const noexcept {
        return _dynamic ? _dynamic->previousPosition : _staticPosition;
    }

    glm::vec3 velocity() const noexcept { return _dynamic ? _dynamic->velocity : glm::vec3(0.0f); }

    void move(const glm::vec3& delta) noexcept {
        if (_dynamic) {
            _dynamic->position += delta;
        }
    }

    void addVelocity(const glm::vec3& delta) noexcept {
        if (_dynamic) {
            _dynamic->velocity += delta;
        }
    }

  private:
    DynamicBody* _dynamic = nullptr;
    glm::vec3 _staticPosition = glm::vec3(0.0f);
};

} // namespace vax::physics