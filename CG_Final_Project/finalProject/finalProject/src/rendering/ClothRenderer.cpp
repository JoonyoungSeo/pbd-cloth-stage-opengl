#include "ClothRenderer.h"

#include <cstddef>
#include <algorithm>
#include <utility>
#include <vector>

#include <glm/geometric.hpp>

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
        GL_DYNAMIC_DRAW);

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
      indexCount_(std::exchange(other.indexCount_, 0)),
      sortedIndices_(std::move(other.sortedIndices_)),
      usingSortedIndices_(std::exchange(other.usingSortedIndices_, false))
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
        sortedIndices_ = std::move(other.sortedIndices_);
        usingSortedIndices_ = std::exchange(other.usingSortedIndices_, false);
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
    sortedIndices_.clear();
    usingSortedIndices_ = false;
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

void ClothRenderer::updateTriangleOrder(
    const Cloth& cloth,
    const glm::vec3& cameraPosition,
    const glm::vec3& cameraForward)
{
    struct TriangleDepth {
        uint32_t i0;
        uint32_t i1;
        uint32_t i2;
        float depth;
    };

    const std::vector<ClothVertex>& vertices = cloth.vertices();
    const std::vector<uint32_t>& indices = cloth.indices();
    std::vector<TriangleDepth> triangles;
    triangles.reserve(indices.size() / 3);

    const glm::vec3 forward = glm::normalize(cameraForward);
    for (size_t i = 0; i + 2 < indices.size(); i += 3) {
        const uint32_t i0 = indices[i];
        const uint32_t i1 = indices[i + 1];
        const uint32_t i2 = indices[i + 2];
        const glm::vec3 centroid =
            (vertices[i0].position + vertices[i1].position + vertices[i2].position) / 3.0f;
        const float depth = glm::dot(centroid - cameraPosition, forward);
        triangles.push_back({i0, i1, i2, depth});
    }

    std::sort(triangles.begin(), triangles.end(), [](const TriangleDepth& a, const TriangleDepth& b) {
        return a.depth > b.depth;
    });

    if (sortedIndices_.capacity() < indices.size()) {
        sortedIndices_.reserve(indices.size());
    }
    sortedIndices_.clear();
    for (const TriangleDepth& triangle : triangles) {
        sortedIndices_.push_back(triangle.i0);
        sortedIndices_.push_back(triangle.i1);
        sortedIndices_.push_back(triangle.i2);
    }

    updateIndexBuffer(sortedIndices_);
    usingSortedIndices_ = true;
}

void ClothRenderer::restoreTriangleOrder(const Cloth& cloth)
{
    if (!usingSortedIndices_) {
        return;
    }

    updateIndexBuffer(cloth.indices());
    usingSortedIndices_ = false;
}

void ClothRenderer::updateIndexBuffer(const std::vector<uint32_t>& indices)
{
    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo_);
    glBufferSubData(
        GL_ELEMENT_ARRAY_BUFFER,
        0,
        static_cast<GLsizeiptr>(indices.size() * sizeof(uint32_t)),
        indices.data());
}

void ClothRenderer::draw() const
{
    glBindVertexArray(vao_);
    glDrawElements(GL_TRIANGLES, indexCount_, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
}
