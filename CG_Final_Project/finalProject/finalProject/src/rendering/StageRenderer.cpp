#include "StageRenderer.h"

#include <cstddef>
#include <cmath>
#include <utility>

#include <glm/geometric.hpp>

namespace {
void addStrip(
    std::vector<StageVertex>& vertices,
    std::vector<uint32_t>& indices,
    const glm::vec3& center,
    float length,
    float width,
    const glm::vec3& color)
{
    const uint32_t startIndex = static_cast<uint32_t>(vertices.size());
    const glm::vec3 normal(0.0f, 1.0f, 0.0f);
    const float halfLength = length * 0.5f;
    const float halfWidth = width * 0.5f;

    vertices.push_back({center + glm::vec3(-halfLength, 0.0f, -halfWidth), normal, color});
    vertices.push_back({center + glm::vec3( halfLength, 0.0f, -halfWidth), normal, color});
    vertices.push_back({center + glm::vec3( halfLength, 0.0f,  halfWidth), normal, color});
    vertices.push_back({center + glm::vec3(-halfLength, 0.0f,  halfWidth), normal, color});

    indices.insert(indices.end(), {
        startIndex, startIndex + 1, startIndex + 2,
        startIndex, startIndex + 2, startIndex + 3,
    });
}
} // namespace

StageRenderer::StageRenderer()
{
    buildFloor();
    buildLightStrips();
    buildLightCone();
}

StageRenderer::~StageRenderer()
{
    release();
}

StageRenderer::StageRenderer(StageRenderer&& other) noexcept
    : floorVao_(std::exchange(other.floorVao_, 0)),
      floorVbo_(std::exchange(other.floorVbo_, 0)),
      floorEbo_(std::exchange(other.floorEbo_, 0)),
      floorIndexCount_(std::exchange(other.floorIndexCount_, 0)),
      stripVao_(std::exchange(other.stripVao_, 0)),
      stripVbo_(std::exchange(other.stripVbo_, 0)),
      stripEbo_(std::exchange(other.stripEbo_, 0)),
      stripIndexCount_(std::exchange(other.stripIndexCount_, 0)),
      coneVao_(std::exchange(other.coneVao_, 0)),
      coneVbo_(std::exchange(other.coneVbo_, 0)),
      coneEbo_(std::exchange(other.coneEbo_, 0)),
      coneIndexCount_(std::exchange(other.coneIndexCount_, 0))
{
}

StageRenderer& StageRenderer::operator=(StageRenderer&& other) noexcept
{
    if (this != &other) {
        release();
        floorVao_ = std::exchange(other.floorVao_, 0);
        floorVbo_ = std::exchange(other.floorVbo_, 0);
        floorEbo_ = std::exchange(other.floorEbo_, 0);
        floorIndexCount_ = std::exchange(other.floorIndexCount_, 0);
        stripVao_ = std::exchange(other.stripVao_, 0);
        stripVbo_ = std::exchange(other.stripVbo_, 0);
        stripEbo_ = std::exchange(other.stripEbo_, 0);
        stripIndexCount_ = std::exchange(other.stripIndexCount_, 0);
        coneVao_ = std::exchange(other.coneVao_, 0);
        coneVbo_ = std::exchange(other.coneVbo_, 0);
        coneEbo_ = std::exchange(other.coneEbo_, 0);
        coneIndexCount_ = std::exchange(other.coneIndexCount_, 0);
    }
    return *this;
}

void StageRenderer::buildFloor()
{
    const glm::vec3 normal(0.0f, 1.0f, 0.0f);
    const glm::vec3 color(0.130f, 0.145f, 0.165f);
    const float y = -1.085f;

    const std::vector<StageVertex> vertices = {
        {{-4.8f, y, -4.4f}, normal, color},
        {{ 4.8f, y, -4.4f}, normal, color},
        {{ 4.8f, y,  2.8f}, normal, color},
        {{-4.8f, y,  2.8f}, normal, color},
    };
    const std::vector<uint32_t> indices = {0, 1, 2, 0, 2, 3};
    uploadMesh(floorVao_, floorVbo_, floorEbo_, floorIndexCount_, vertices, indices);
}

void StageRenderer::buildLightStrips()
{
    std::vector<StageVertex> vertices;
    std::vector<uint32_t> indices;
    const float y = -1.065f;

    addStrip(vertices, indices, glm::vec3(0.0f, y, -3.35f), 7.2f, 0.055f, glm::vec3(0.10f, 0.75f, 1.00f));
    addStrip(vertices, indices, glm::vec3(-2.4f, y, -1.55f), 2.2f, 0.050f, glm::vec3(1.00f, 0.24f, 0.62f));
    addStrip(vertices, indices, glm::vec3(2.4f, y, -1.55f), 2.2f, 0.050f, glm::vec3(1.00f, 0.24f, 0.62f));
    addStrip(vertices, indices, glm::vec3(0.0f, y, 0.95f), 4.4f, 0.050f, glm::vec3(0.55f, 0.94f, 1.00f));

    uploadMesh(stripVao_, stripVbo_, stripEbo_, stripIndexCount_, vertices, indices);
}

void StageRenderer::buildLightCone()
{
    std::vector<StageVertex> vertices;
    std::vector<uint32_t> indices;
    constexpr int segments = 48;
    constexpr int slices = 64;
    constexpr float twoPi = 6.28318530718f;

    const glm::vec3 apex(-1.8f, 3.2f, 2.8f);
    const glm::vec3 baseCenter(0.0f, -1.02f, -0.8f);
    const glm::vec3 axis = glm::normalize(baseCenter - apex);
    const glm::vec3 reference = std::abs(axis.y) < 0.92f
        ? glm::vec3(0.0f, 1.0f, 0.0f)
        : glm::vec3(1.0f, 0.0f, 0.0f);
    const glm::vec3 right = glm::normalize(glm::cross(axis, reference));
    const glm::vec3 up = glm::normalize(glm::cross(right, axis));
    const glm::vec3 color(0.48f, 0.72f, 1.0f);
    const float radius = 1.55f;

    for (int slice = 0; slice < slices; ++slice) {
        const float t = (static_cast<float>(slice) + 1.0f) / static_cast<float>(slices);
        const glm::vec3 center = apex + (baseCenter - apex) * t;
        const float sliceRadius = radius * t;
        const uint32_t centerIndex = static_cast<uint32_t>(vertices.size());

        vertices.push_back({center, -axis, color});
        for (int i = 0; i < segments; ++i) {
            const float angle = (static_cast<float>(i) / static_cast<float>(segments)) * twoPi;
            const glm::vec3 offset =
                (std::cos(angle) * right + std::sin(angle) * up) * sliceRadius;
            vertices.push_back({center + offset, -axis, color});
        }

        for (int i = 0; i < segments; ++i) {
            const uint32_t current = centerIndex + static_cast<uint32_t>(i + 1);
            const uint32_t next = centerIndex + static_cast<uint32_t>(((i + 1) % segments) + 1);
            indices.insert(indices.end(), {centerIndex, current, next});
        }
    }

    uploadMesh(coneVao_, coneVbo_, coneEbo_, coneIndexCount_, vertices, indices);
}

void StageRenderer::uploadMesh(
    GLuint& vao,
    GLuint& vbo,
    GLuint& ebo,
    GLsizei& indexCount,
    const std::vector<StageVertex>& vertices,
    const std::vector<uint32_t>& indices)
{
    indexCount = static_cast<GLsizei>(indices.size());

    glGenVertexArrays(1, &vao);
    glGenBuffers(1, &vbo);
    glGenBuffers(1, &ebo);

    glBindVertexArray(vao);

    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(
        GL_ARRAY_BUFFER,
        static_cast<GLsizeiptr>(vertices.size() * sizeof(StageVertex)),
        vertices.data(),
        GL_STATIC_DRAW);

    glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
    glBufferData(
        GL_ELEMENT_ARRAY_BUFFER,
        static_cast<GLsizeiptr>(indices.size() * sizeof(uint32_t)),
        indices.data(),
        GL_STATIC_DRAW);

    glEnableVertexAttribArray(0);
    glVertexAttribPointer(
        0,
        3,
        GL_FLOAT,
        GL_FALSE,
        sizeof(StageVertex),
        reinterpret_cast<void*>(offsetof(StageVertex, position)));

    glEnableVertexAttribArray(1);
    glVertexAttribPointer(
        1,
        3,
        GL_FLOAT,
        GL_FALSE,
        sizeof(StageVertex),
        reinterpret_cast<void*>(offsetof(StageVertex, normal)));

    glEnableVertexAttribArray(2);
    glVertexAttribPointer(
        2,
        3,
        GL_FLOAT,
        GL_FALSE,
        sizeof(StageVertex),
        reinterpret_cast<void*>(offsetof(StageVertex, color)));

    glBindVertexArray(0);
}

void StageRenderer::release()
{
    if (coneEbo_ != 0) {
        glDeleteBuffers(1, &coneEbo_);
        coneEbo_ = 0;
    }
    if (coneVbo_ != 0) {
        glDeleteBuffers(1, &coneVbo_);
        coneVbo_ = 0;
    }
    if (coneVao_ != 0) {
        glDeleteVertexArrays(1, &coneVao_);
        coneVao_ = 0;
    }

    if (stripEbo_ != 0) {
        glDeleteBuffers(1, &stripEbo_);
        stripEbo_ = 0;
    }
    if (stripVbo_ != 0) {
        glDeleteBuffers(1, &stripVbo_);
        stripVbo_ = 0;
    }
    if (stripVao_ != 0) {
        glDeleteVertexArrays(1, &stripVao_);
        stripVao_ = 0;
    }

    if (floorEbo_ != 0) {
        glDeleteBuffers(1, &floorEbo_);
        floorEbo_ = 0;
    }
    if (floorVbo_ != 0) {
        glDeleteBuffers(1, &floorVbo_);
        floorVbo_ = 0;
    }
    if (floorVao_ != 0) {
        glDeleteVertexArrays(1, &floorVao_);
        floorVao_ = 0;
    }

    floorIndexCount_ = 0;
    stripIndexCount_ = 0;
    coneIndexCount_ = 0;
}

void StageRenderer::drawFloor() const
{
    glBindVertexArray(floorVao_);
    glDrawElements(GL_TRIANGLES, floorIndexCount_, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
}

void StageRenderer::drawLightStrips() const
{
    glBindVertexArray(stripVao_);
    glDrawElements(GL_TRIANGLES, stripIndexCount_, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
}

void StageRenderer::drawLightCone() const
{
    glBindVertexArray(coneVao_);
    glDrawElements(GL_TRIANGLES, coneIndexCount_, GL_UNSIGNED_INT, nullptr);
    glBindVertexArray(0);
}
