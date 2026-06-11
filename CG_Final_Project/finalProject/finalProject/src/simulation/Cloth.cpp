#include "Cloth.h"

#include <stdexcept>

Cloth::Cloth(float width, float height, int numX, int numY)
    : numX_(numX),
      numY_(numY)
{
    if (width <= 0.0f || height <= 0.0f) {
        throw std::invalid_argument("Cloth width and height must be positive.");
    }
    if (numX_ <= 0 || numY_ <= 0) {
        throw std::invalid_argument("Cloth subdivisions must be positive.");
    }

    buildGrid(width, height);
}

void Cloth::buildGrid(float width, float height)
{
    vertices_.clear();
    indices_.clear();
    vertices_.reserve(static_cast<size_t>((numX_ + 1) * (numY_ + 1)));
    indices_.reserve(static_cast<size_t>(numX_ * numY_ * 6));

    for (int y = 0; y <= numY_; ++y) {
        const float v = static_cast<float>(y) / static_cast<float>(numY_);
        for (int x = 0; x <= numX_; ++x) {
            const float u = static_cast<float>(x) / static_cast<float>(numX_);
            const float px = (u - 0.5f) * width;
            const float py = (0.5f - v) * height;

            vertices_.push_back({
                glm::vec3(px, py, 0.0f),
                glm::vec3(0.0f, 0.0f, 1.0f)
            });
        }
    }

    for (int y = 0; y < numY_; ++y) {
        for (int x = 0; x < numX_; ++x) {
            const uint32_t topLeft = static_cast<uint32_t>(vertexIndex(x, y));
            const uint32_t topRight = static_cast<uint32_t>(vertexIndex(x + 1, y));
            const uint32_t bottomLeft = static_cast<uint32_t>(vertexIndex(x, y + 1));
            const uint32_t bottomRight = static_cast<uint32_t>(vertexIndex(x + 1, y + 1));

            indices_.push_back(topLeft);
            indices_.push_back(bottomLeft);
            indices_.push_back(topRight);

            indices_.push_back(topRight);
            indices_.push_back(bottomLeft);
            indices_.push_back(bottomRight);
        }
    }
}

int Cloth::vertexIndex(int x, int y) const
{
    return y * (numX_ + 1) + x;
}
