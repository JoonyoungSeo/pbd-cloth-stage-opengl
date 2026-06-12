#pragma once

#include <glm/glm.hpp>

#include "Constraint.h"
#include "Particle.h"

#include <cstdint>
#include <vector>

struct ClothVertex {
    glm::vec3 position;
    glm::vec3 normal;
};

class Cloth {
public:
    Cloth(float width, float height, int numX, int numY);

    void step(float dt);
    void setSolverIterations(int iterations);
    void setDamping(float damping);
    void setWindStrength(float strength);
    void setWindDirection(const glm::vec3& direction);
    void setFloorCollisionEnabled(bool enabled);
    void setSphereCollisionEnabled(bool enabled);

    const std::vector<ClothVertex>& vertices() const { return vertices_; }
    const std::vector<uint32_t>& indices() const { return indices_; }
    const std::vector<Particle>& particles() const { return particles_; }

    int numX() const { return numX_; }
    int numY() const { return numY_; }
    int solverIterations() const { return solverIterations_; }
    float damping() const { return damping_; }
    float windStrength() const { return windStrength_; }
    glm::vec3 windDirection() const { return windDirection_; }
    bool floorCollisionEnabled() const { return floorCollisionEnabled_; }
    bool sphereCollisionEnabled() const { return sphereCollisionEnabled_; }
    float floorHeight() const { return floorHeight_; }
    glm::vec3 sphereCenter() const { return sphereCenter_; }
    float sphereRadius() const { return sphereRadius_; }

private:
    void buildGrid(float width, float height);
    void buildStructuralConstraints();
    void buildShearConstraints();
    void buildBendingConstraints();
    void addConstraint(std::vector<DistanceConstraint>& constraints, int particleA, int particleB);

    void applyForces(float dt);
    void applyWindForces(float dt);
    void predictPositions(float dt);
    void solveConstraints();
    void solveConstraintGroup(const std::vector<DistanceConstraint>& constraints, float stiffness);
    void solveCollisions();
    void solveFloorCollision(Particle& particle) const;
    void solveSphereCollision(Particle& particle) const;
    void updateVelocities(float dt);
    void syncVerticesFromParticles();
    void recalculateNormals();

    int vertexIndex(int x, int y) const;

    int numX_;
    int numY_;
    int solverIterations_ = 12;
    float damping_ = 0.990f;
    float structuralStiffness_ = 1.0f;
    float shearStiffness_ = 0.88f;
    float bendingStiffness_ = 0.25f;
    glm::vec3 gravity_ = glm::vec3(0.0f, -9.81f, 0.0f);
    glm::vec3 windDirection_ = glm::normalize(glm::vec3(0.65f, 0.12f, 0.75f));
    float windStrength_ = 2.4f;
    float elapsedTime_ = 0.0f;
    bool floorCollisionEnabled_ = true;
    bool sphereCollisionEnabled_ = true;
    float floorHeight_ = -1.09f;
    glm::vec3 sphereCenter_ = glm::vec3(0.0f, -0.35f, -1.35f);
    float sphereRadius_ = 0.55f;
    float collisionOffset_ = 0.015f;
    float floorFriction_ = 0.42f;
    float floorRestitution_ = 0.08f;

    std::vector<Particle> particles_;
    std::vector<DistanceConstraint> structuralConstraints_;
    std::vector<DistanceConstraint> shearConstraints_;
    std::vector<DistanceConstraint> bendingConstraints_;
    std::vector<ClothVertex> vertices_;
    std::vector<uint32_t> indices_;
};
