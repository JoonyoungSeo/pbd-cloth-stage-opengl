#pragma once

#include <glm/glm.hpp>

#include <cstdint>
#include <vector>

struct ClothVertex {
    glm::vec3 position;
    glm::vec3 normal;
};

class Cloth {
public:
    Cloth(float width, float height, int numX, int numY);

    const std::vector<ClothVertex>& vertices() const { return vertices_; }
    const std::vector<uint32_t>& indices() const { return indices_; }

    int numX() const { return numX_; }
    int numY() const { return numY_; }

private:
    void buildGrid(float width, float height);
    int vertexIndex(int x, int y) const;

    int numX_;
    int numY_;
    std::vector<ClothVertex> vertices_;
    std::vector<uint32_t> indices_;
};
