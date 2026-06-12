#pragma once

#include "../simulation/Cloth.h"

#include <glad/glad.h>
#include <glm/glm.hpp>

#include <vector>

class ClothRenderer {
public:
    explicit ClothRenderer(const Cloth& cloth);
    ~ClothRenderer();

    ClothRenderer(const ClothRenderer&) = delete;
    ClothRenderer& operator=(const ClothRenderer&) = delete;

    ClothRenderer(ClothRenderer&& other) noexcept;
    ClothRenderer& operator=(ClothRenderer&& other) noexcept;

    void updateVertexBuffer(const Cloth& cloth);
    void updateTriangleOrder(const Cloth& cloth, const glm::vec3& cameraPosition, const glm::vec3& cameraForward);
    void restoreTriangleOrder(const Cloth& cloth);
    void draw() const;

private:
    void release();
    void updateIndexBuffer(const std::vector<uint32_t>& indices);

    GLuint vao_ = 0;
    GLuint vbo_ = 0;
    GLuint ebo_ = 0;
    GLsizei indexCount_ = 0;
    std::vector<uint32_t> sortedIndices_;
    bool usingSortedIndices_ = false;
};
