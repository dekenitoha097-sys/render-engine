#pragma once

#include <algorithm>
#include <cmath>

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "platform/window/window.hpp"

namespace syeagine::examples {

class FreeCamera {
  public:
    void update(const platform::Window &window, float deltaTime) {
        constexpr float mouseSensitivity = 0.12F;
        constexpr float movementSpeed = 4.5F;

        const auto cursor = window.cursorPosition();
        if (!hasPreviousCursor_) {
            previousCursorX_ = cursor.x;
            previousCursorY_ = cursor.y;
            hasPreviousCursor_ = true;
        } else {
            yaw_ += static_cast<float>(cursor.x - previousCursorX_) * mouseSensitivity;
            pitch_ -= static_cast<float>(cursor.y - previousCursorY_) * mouseSensitivity;
            pitch_ = std::clamp(pitch_, -85.0F, 85.0F);
            previousCursorX_ = cursor.x;
            previousCursorY_ = cursor.y;
        }

        const glm::vec3 forward = forwardDirection();
        const glm::vec3 horizontalForward = glm::normalize(glm::vec3(forward.x, 0.0F, forward.z));
        const glm::vec3 right = glm::normalize(glm::cross(horizontalForward, worldUp_));
        const float distance = movementSpeed * deltaTime;

        if (window.isKeyPressed(platform::Key::W)) {
            position_ += horizontalForward * distance;
        }
        if (window.isKeyPressed(platform::Key::S)) {
            position_ -= horizontalForward * distance;
        }
        if (window.isKeyPressed(platform::Key::A)) {
            position_ -= right * distance;
        }
        if (window.isKeyPressed(platform::Key::D)) {
            position_ += right * distance;
        }
        if (window.isKeyPressed(platform::Key::Space)) {
            position_.y += distance;
        }
        if (window.isKeyPressed(platform::Key::LeftShift)) {
            position_.y -= distance;
        }
    }

    [[nodiscard]] glm::mat4 view() const {
        return glm::lookAt(position_, position_ + forwardDirection(), worldUp_);
    }

    [[nodiscard]] glm::mat4 projection(float aspectRatio) const {
        return glm::perspective(glm::radians(60.0F), aspectRatio, 0.1F, 100.0F);
    }

  private:
    [[nodiscard]] glm::vec3 forwardDirection() const {
        const float yawRadians = glm::radians(yaw_);
        const float pitchRadians = glm::radians(pitch_);
        return glm::normalize(glm::vec3(std::cos(yawRadians) * std::cos(pitchRadians),
                                        std::sin(pitchRadians),
                                        std::sin(yawRadians) * std::cos(pitchRadians)));
    }

    glm::vec3 position_{4.6F, 3.2F, 6.2F};
    glm::vec3 worldUp_{0.0F, 1.0F, 0.0F};
    float yaw_{-126.5F};
    float pitch_{-19.0F};
    double previousCursorX_{};
    double previousCursorY_{};
    bool hasPreviousCursor_{};
};

} // namespace syeagine::examples
