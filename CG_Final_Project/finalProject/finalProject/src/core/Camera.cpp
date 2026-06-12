#include "Camera.h"

#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>

Camera::Camera(glm::vec3 position)
    : position_(position)
{
    updateVectors();
}

glm::mat4 Camera::viewMatrix() const
{
    return glm::lookAt(position_, position_ + front_, up_);
}

void Camera::processKeyboard(CameraMovement direction, float deltaTime)
{
    const float velocity = movementSpeed_ * deltaTime;
    if (direction == CameraMovement::Forward) {
        position_ += front_ * velocity;
    }
    if (direction == CameraMovement::Backward) {
        position_ -= front_ * velocity;
    }
    if (direction == CameraMovement::Left) {
        position_ -= right_ * velocity;
    }
    if (direction == CameraMovement::Right) {
        position_ += right_ * velocity;
    }
    if (direction == CameraMovement::Up) {
        position_ += worldUp_ * velocity;
    }
    if (direction == CameraMovement::Down) {
        position_ -= worldUp_ * velocity;
    }
}

void Camera::processMouseMovement(float xOffset, float yOffset, bool constrainPitch)
{
    yaw_ += xOffset * mouseSensitivity_;
    pitch_ += yOffset * mouseSensitivity_;

    if (constrainPitch) {
        pitch_ = std::clamp(pitch_, -89.0f, 89.0f);
    }

    updateVectors();
}

void Camera::processMouseScroll(float yOffset)
{
    zoom_ = std::clamp(zoom_ - yOffset, 1.0f, 70.0f);
}

void Camera::updateVectors()
{
    const float yawRadians = glm::radians(yaw_);
    const float pitchRadians = glm::radians(pitch_);

    glm::vec3 front;
    front.x = std::cos(yawRadians) * std::cos(pitchRadians);
    front.y = std::sin(pitchRadians);
    front.z = std::sin(yawRadians) * std::cos(pitchRadians);

    front_ = glm::normalize(front);
    right_ = glm::normalize(glm::cross(front_, worldUp_));
    up_ = glm::normalize(glm::cross(right_, front_));
}
