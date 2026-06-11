#pragma once

#include <glad/glad.h>
#include <glm/glm.hpp>

#include <cstdint>
#include <vector>

struct StageVertex {
    glm::vec3 position;
    glm::vec3 normal;
    glm::vec3 color;
};

class StageRenderer {
public:
    StageRenderer();
    ~StageRenderer();

    StageRenderer(const StageRenderer&) = delete;
    StageRenderer& operator=(const StageRenderer&) = delete;

    StageRenderer(StageRenderer&& other) noexcept;
    StageRenderer& operator=(StageRenderer&& other) noexcept;

    void drawFloor() const;
    void drawLightStrips() const;
    void drawLightCone() const;

private:
    void buildFloor();
    void buildLightStrips();
    void buildLightCone();
    void uploadMesh(
        GLuint& vao,
        GLuint& vbo,
        GLuint& ebo,
        GLsizei& indexCount,
        const std::vector<StageVertex>& vertices,
        const std::vector<uint32_t>& indices);
    void release();

    GLuint floorVao_ = 0;
    GLuint floorVbo_ = 0;
    GLuint floorEbo_ = 0;
    GLsizei floorIndexCount_ = 0;

    GLuint stripVao_ = 0;
    GLuint stripVbo_ = 0;
    GLuint stripEbo_ = 0;
    GLsizei stripIndexCount_ = 0;

    GLuint coneVao_ = 0;
    GLuint coneVbo_ = 0;
    GLuint coneEbo_ = 0;
    GLsizei coneIndexCount_ = 0;
};
