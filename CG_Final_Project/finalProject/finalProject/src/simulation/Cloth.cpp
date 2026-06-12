#include "Cloth.h"

#include <glm/geometric.hpp>

#include <algorithm>
#include <cmath>
#include <stdexcept>

namespace {
constexpr float kPositionEpsilon = 1.0e-6f;
}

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
    buildStructuralConstraints();
    buildShearConstraints();
    buildBendingConstraints();
    recalculateNormals();
}

void Cloth::step(float dt)
{
    if (dt <= 0.0f) {
        return;
    }

    elapsedTime_ += dt;
    applyForces(dt);
    predictPositions(dt);
    solveConstraints();
    updateVelocities(dt);
    syncVerticesFromParticles();
    recalculateNormals();
}

void Cloth::setSolverIterations(int iterations)
{
    solverIterations_ = std::max(1, iterations);
}

void Cloth::setDamping(float damping)
{
    damping_ = std::clamp(damping, 0.0f, 1.0f);
}

void Cloth::setWindStrength(float strength)
{
    windStrength_ = std::max(0.0f, strength);
}

void Cloth::setWindDirection(const glm::vec3& direction)
{
    if (glm::dot(direction, direction) <= kPositionEpsilon) {
        return;
    }

    windDirection_ = glm::normalize(direction);
}

void Cloth::setFloorCollisionEnabled(bool enabled)
{
    floorCollisionEnabled_ = enabled;
}

void Cloth::setSphereCollisionEnabled(bool enabled)
{
    sphereCollisionEnabled_ = enabled;
}

void Cloth::buildGrid(float width, float height)
{
    particles_.clear();
    vertices_.clear();
    indices_.clear();
    particles_.reserve(static_cast<size_t>((numX_ + 1) * (numY_ + 1)));
    vertices_.reserve(static_cast<size_t>((numX_ + 1) * (numY_ + 1)));
    indices_.reserve(static_cast<size_t>(numX_ * numY_ * 6));

    for (int y = 0; y <= numY_; ++y) {
        const float v = static_cast<float>(y) / static_cast<float>(numY_);
        for (int x = 0; x <= numX_; ++x) {
            const float u = static_cast<float>(x) / static_cast<float>(numX_);
            const float px = (u - 0.5f) * width;
            const float py = 1.15f;
            const float pz = -v * height;
            const glm::vec3 position(px, py, pz);

            Particle particle;
            particle.position = position;
            particle.previousPosition = position;
            particle.velocity = glm::vec3(0.0f);
            particle.inverseMass = (y == 0) ? 0.0f : 1.0f;

            particles_.push_back(particle);

            vertices_.push_back({
                position,
                glm::vec3(0.0f, 1.0f, 0.0f)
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
            indices_.push_back(topRight);
            indices_.push_back(bottomLeft);

            indices_.push_back(topRight);
            indices_.push_back(bottomRight);
            indices_.push_back(bottomLeft);
        }
    }
}

void Cloth::buildStructuralConstraints()
{
    structuralConstraints_.clear();
    structuralConstraints_.reserve(static_cast<size_t>(numY_ * (numX_ + 1) + numX_ * (numY_ + 1)));

    for (int y = 0; y <= numY_; ++y) {
        for (int x = 0; x < numX_; ++x) {
            addConstraint(structuralConstraints_, vertexIndex(x, y), vertexIndex(x + 1, y));
        }
    }

    for (int y = 0; y < numY_; ++y) {
        for (int x = 0; x <= numX_; ++x) {
            addConstraint(structuralConstraints_, vertexIndex(x, y), vertexIndex(x, y + 1));
        }
    }
}

void Cloth::buildShearConstraints()
{
    shearConstraints_.clear();
    shearConstraints_.reserve(static_cast<size_t>(numX_ * numY_ * 2));

    for (int y = 0; y < numY_; ++y) {
        for (int x = 0; x < numX_; ++x) {
            addConstraint(shearConstraints_, vertexIndex(x, y), vertexIndex(x + 1, y + 1));
            addConstraint(shearConstraints_, vertexIndex(x + 1, y), vertexIndex(x, y + 1));
        }
    }
}

void Cloth::buildBendingConstraints()
{
    bendingConstraints_.clear();
    const int horizontalCount = std::max(0, numX_ - 1) * (numY_ + 1);
    const int verticalCount = std::max(0, numY_ - 1) * (numX_ + 1);
    bendingConstraints_.reserve(static_cast<size_t>(horizontalCount + verticalCount));

    for (int y = 0; y <= numY_; ++y) {
        for (int x = 0; x + 2 <= numX_; ++x) {
            addConstraint(bendingConstraints_, vertexIndex(x, y), vertexIndex(x + 2, y));
        }
    }

    for (int y = 0; y + 2 <= numY_; ++y) {
        for (int x = 0; x <= numX_; ++x) {
            addConstraint(bendingConstraints_, vertexIndex(x, y), vertexIndex(x, y + 2));
        }
    }
}

void Cloth::addConstraint(std::vector<DistanceConstraint>& constraints, int particleA, int particleB)
{
    const glm::vec3 delta = particles_[particleB].position - particles_[particleA].position;
    constraints.push_back({
        particleA,
        particleB,
        glm::length(delta)
    });
}

void Cloth::applyForces(float dt)
{
    for (Particle& particle : particles_) {
        if (particle.pinned()) {
            particle.velocity = glm::vec3(0.0f);
            continue;
        }

        particle.velocity += gravity_ * dt;
        particle.velocity *= damping_;
    }

    applyWindForces(dt);
}

void Cloth::applyWindForces(float dt)
{
    if (windStrength_ <= 0.0f) {
        return;
    }

    const float gust =
        0.65f +
        0.25f * std::sin(elapsedTime_ * 1.7f) +
        0.10f * std::sin(elapsedTime_ * 4.3f);
    const glm::vec3 baseWind = windDirection_ * windStrength_ * gust;

    for (size_t i = 0; i < particles_.size(); ++i) {
        Particle& particle = particles_[i];
        if (particle.pinned()) {
            continue;
        }

        const glm::vec3 normal = vertices_[i].normal;
        const float exposure = 0.35f + 0.65f * std::abs(glm::dot(normal, windDirection_));
        particle.velocity += baseWind * exposure * dt;
    }
}

void Cloth::predictPositions(float dt)
{
    for (Particle& particle : particles_) {
        particle.previousPosition = particle.position;

        if (!particle.pinned()) {
            particle.position += particle.velocity * dt;
        }
    }
}

void Cloth::solveConstraints()
{
    for (int iteration = 0; iteration < solverIterations_; ++iteration) {
        solveConstraintGroup(structuralConstraints_, structuralStiffness_);
        solveConstraintGroup(shearConstraints_, shearStiffness_);
        solveConstraintGroup(bendingConstraints_, bendingStiffness_);
        solveCollisions();
    }
}

void Cloth::solveConstraintGroup(const std::vector<DistanceConstraint>& constraints, float stiffness)
{
    if (stiffness <= 0.0f) {
        return;
    }

    for (const DistanceConstraint& constraint : constraints) {
        Particle& particleA = particles_[constraint.particleA];
        Particle& particleB = particles_[constraint.particleB];

        const float weightA = particleA.inverseMass;
        const float weightB = particleB.inverseMass;
        const float weightSum = weightA + weightB;
        if (weightSum <= 0.0f) {
            continue;
        }

        const glm::vec3 delta = particleB.position - particleA.position;
        const float distance = glm::length(delta);
        if (distance <= kPositionEpsilon) {
            continue;
        }

        // PBD distance projection: C(x) = |x_b - x_a| - restLength.
        // Structural/shear constraints stay stiff; bending is softer so the cloth can fold.
        const glm::vec3 direction = delta / distance;
        const glm::vec3 correction = stiffness * ((distance - constraint.restLength) / weightSum) * direction;

        particleA.position += weightA * correction;
        particleB.position -= weightB * correction;
    }
}

void Cloth::solveCollisions()
{
    for (Particle& particle : particles_) {
        if (particle.pinned()) {
            continue;
        }

        if (floorCollisionEnabled_) {
            solveFloorCollision(particle);
        }
        if (sphereCollisionEnabled_) {
            solveSphereCollision(particle);
        }
    }
}

void Cloth::solveFloorCollision(Particle& particle) const
{
    const float minimumHeight = floorHeight_ + collisionOffset_;
    if (particle.position.y < minimumHeight) {
        const float penetration = minimumHeight - particle.position.y;
        const glm::vec3 tangentDisplacement(
            particle.position.x - particle.previousPosition.x,
            0.0f,
            particle.position.z - particle.previousPosition.z);
        const float tangentRetain = std::clamp(1.0f - floorFriction_, 0.0f, 1.0f);

        particle.position.y = minimumHeight;
        particle.previousPosition.y = minimumHeight - penetration * floorRestitution_;
        particle.previousPosition.x = particle.position.x - tangentDisplacement.x * tangentRetain;
        particle.previousPosition.z = particle.position.z - tangentDisplacement.z * tangentRetain;
    }
}

void Cloth::solveSphereCollision(Particle& particle) const
{
    const glm::vec3 offset = particle.position - sphereCenter_;
    const float distanceSquared = glm::dot(offset, offset);
    const float minimumDistance = sphereRadius_ + collisionOffset_;
    const float minimumDistanceSquared = minimumDistance * minimumDistance;

    if (distanceSquared >= minimumDistanceSquared) {
        return;
    }

    if (distanceSquared <= kPositionEpsilon) {
        particle.position = sphereCenter_ + glm::vec3(0.0f, minimumDistance, 0.0f);
        return;
    }

    const glm::vec3 direction = offset / std::sqrt(distanceSquared);
    particle.position = sphereCenter_ + direction * minimumDistance;
}

void Cloth::updateVelocities(float dt)
{
    for (Particle& particle : particles_) {
        if (particle.pinned()) {
            particle.velocity = glm::vec3(0.0f);
            continue;
        }

        particle.velocity = (particle.position - particle.previousPosition) / dt;
    }
}

void Cloth::syncVerticesFromParticles()
{
    for (size_t i = 0; i < vertices_.size(); ++i) {
        vertices_[i].position = particles_[i].position;
    }
}

void Cloth::recalculateNormals()
{
    for (ClothVertex& vertex : vertices_) {
        vertex.normal = glm::vec3(0.0f);
    }

    for (size_t i = 0; i + 2 < indices_.size(); i += 3) {
        ClothVertex& vertexA = vertices_[indices_[i]];
        ClothVertex& vertexB = vertices_[indices_[i + 1]];
        ClothVertex& vertexC = vertices_[indices_[i + 2]];

        const glm::vec3 edgeA = vertexB.position - vertexA.position;
        const glm::vec3 edgeB = vertexC.position - vertexA.position;
        const glm::vec3 faceNormal = glm::cross(edgeA, edgeB);

        if (glm::dot(faceNormal, faceNormal) <= kPositionEpsilon) {
            continue;
        }

        vertexA.normal += faceNormal;
        vertexB.normal += faceNormal;
        vertexC.normal += faceNormal;
    }

    for (ClothVertex& vertex : vertices_) {
        if (glm::dot(vertex.normal, vertex.normal) <= kPositionEpsilon) {
            vertex.normal = glm::vec3(0.0f, 1.0f, 0.0f);
        } else {
            vertex.normal = glm::normalize(vertex.normal);
        }
    }
}

int Cloth::vertexIndex(int x, int y) const
{
    return y * (numX_ + 1) + x;
}
