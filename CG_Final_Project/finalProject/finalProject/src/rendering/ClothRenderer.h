#pragma once

#include "../simulation/Cloth.h"

#include <glad/glad.h>

class ClothRenderer {
public:
    explicit ClothRenderer(const Cloth& cloth);
    ~ClothRenderer();

    ClothRenderer(const ClothRenderer&) = delete;
    ClothRenderer& operator=(const ClothRenderer&) = delete;

    ClothRenderer(ClothRenderer&& other) noexcept;
    ClothRenderer& operator=(ClothRenderer&& other) noexcept;

    void updateVertexBuffer(const Cloth& cloth);
    void draw() const;

private:
    void release();

    GLuint vao_ = 0;
    GLuint vbo_ = 0;
    GLuint ebo_ = 0;
    GLsizei indexCount_ = 0;
};
