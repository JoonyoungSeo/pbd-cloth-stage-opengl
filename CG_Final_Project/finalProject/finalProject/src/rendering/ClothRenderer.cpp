#include "ClothRenderer.h"

#include <cstddef>
#include <utility>

ClothRenderer::ClothRenderer(const Cloth& cloth)
{
    indexCount_ = static_cast<GLsizei>(cloth.indices().size());

    glGenVertexArrays(1, &vao_);
    glGenBuffers(1, &vbo_);
    glGenBuffers(1, &ebo_);

    glBindVertexArray(vao_);

    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferData(
        GL_ARRAY_BUFFER,
        static_cast<GLsizeiptr>(cloth.vertices().size() * sizeof(ClothVertex)),
        cloth.vertices().data(),
        GL_DYNAMIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo_);
    glBufferData(
        GL_ELEMENT_ARRAY_BUFFER,
        static_cast<GLsizeiptr>(cloth.indices().size() * sizeof(uint32_t)),
        cloth.indices().data(),
        GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(
        0,
        3,
        GL_FLOAT,
        GL_FALSE,
        sizeof(ClothVertex),
        reinterpret_cast<void*>(offsetof(ClothVertex, position)));

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(
        1,
        3,
        GL_FLOAT,
        GL_FALSE,
        sizeof(ClothVertex),
        reinterpret_cast<void*>(offsetof(ClothVertex, normal)));

    glBindVertexArray(0);
}

ClothRenderer::~ClothRenderer()
{
    release();
}

ClothRenderer::ClothRenderer(ClothRenderer&& other) noexcept
    : vao_(std::exchange(other.vao_, 0)),
      vbo_(std::exchange(other.vbo_, 0)),
      ebo_(std::exchange(other.ebo_, 0)),
      indexCount_(std::exchange(other.indexCount_, 0))
{
}

ClothRenderer& ClothRenderer::operator=(ClothRenderer&& other) noexcept
{
    if (this != &other) {
        release();
        vao_ = std::exchange(other.vao_, 0);
        vbo_ = std::exchange(other.vbo_, 0);
        ebo_ = std::exchange(other.ebo_, 0);
        indexCount_ = std::exchange(other.indexCount_, 0);
    }
    return *this;
}

void ClothRenderer::release()
{
    if (ebo_ != 0) {
        glDeleteBuffers(1, &ebo_);
        ebo_ = 0;
    }
    if (vbo_ != 0) {
        glDeleteBuffers(1, &vbo_);
        vbo_ = 0;
    }
    if (vao_ != 0) {
        glDeleteVertexArrays(1, &vao_);
        vao_ = 0;
    }
    indexCount_ = 0;
}

void ClothRenderer::updateVertexBuffer(const Cloth& cloth)
{
    glBindBuffer(GL_ARRAY_BUFFER, vbo_);
    glBufferSubData(
        GL_ARRAY_BUFFER,
        0,
        static_cast<GLsizeiptr>(cloth.vertices().size() * sizeof(ClothVertex)),
        cloth.vertices().data());
}

void ClothRenderer::draw() const
{
    glBindVertexArray(vao_);
    glDrawElements(GL_TRIANGLES, indexCount_, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
}
