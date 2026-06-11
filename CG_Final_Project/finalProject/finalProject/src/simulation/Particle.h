#pragma once

#include <glm/glm.hpp>

struct Particle {
    glm::vec3 position = glm::vec3(0.0f);
    glm::vec3 previousPosition = glm::vec3(0.0f);
    glm::vec3 velocity = glm::vec3(0.0f);
    float inverseMass = 1.0f;

    bool pinned() const { return inverseMass == 0.0f; }
};
