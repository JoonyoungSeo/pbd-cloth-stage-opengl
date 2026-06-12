#pragma once

#include <glm/glm.hpp>

enum class CameraMovement {
    Forward,
    Backward,
    Left,
    Right,
    Up,
    Down
};

class Camera {
public:
    explicit Camera(glm::vec3 position = glm::vec3(0.0f, 0.2f, 6.0f));

    glm::mat4 viewMatrix() const;
    glm::vec3 position() const { return position_; }
    glm::vec3 front() const { return front_; }
    float zoom() const { return zoom_; }

    void processKeyboard(CameraMovement direction, float deltaTime);
    void processMouseMovement(float xOffset, float yOffset, bool constrainPitch = true);
    void processMouseScroll(float yOffset);

private:
    void updateVectors();

    glm::vec3 position_;
    glm::vec3 front_ = glm::vec3(0.0f, 0.0f, -1.0f);
    glm::vec3 up_ = glm::vec3(0.0f, 1.0f, 0.0f);
    glm::vec3 right_ = glm::vec3(1.0f, 0.0f, 0.0f);
    glm::vec3 worldUp_ = glm::vec3(0.0f, 1.0f, 0.0f);

    float yaw_ = -90.0f;
    float pitch_ = 0.0f;
    float movementSpeed_ = 3.0f;
    float mouseSensitivity_ = 0.1f;
    float zoom_ = 45.0f;
};
