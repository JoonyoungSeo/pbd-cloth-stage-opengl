#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include "core/Camera.h"
#include "core/Shader.h"
#include "rendering/ClothRenderer.h"
#include "simulation/Cloth.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
constexpr int kInitialWidth = 1280;
constexpr int kInitialHeight = 720;
constexpr float kMaxSimulationStep = 1.0f / 30.0f;

Camera gCamera(glm::vec3(0.0f, 0.45f, 5.5f));
float gLastX = kInitialWidth * 0.5f;
float gLastY = kInitialHeight * 0.5f;
bool gFirstMouse = true;
float gDeltaTime = 0.0f;
float gLastFrame = 0.0f;

void framebufferSizeCallback(GLFWwindow*, int width, int height)
{
    glViewport(0, 0, width, height);
}

void mouseCallback(GLFWwindow*, double xPos, double yPos)
{
    const float currentX = static_cast<float>(xPos);
    const float currentY = static_cast<float>(yPos);

    if (gFirstMouse) {
        gLastX = currentX;
        gLastY = currentY;
        gFirstMouse = false;
    }

    const float xOffset = currentX - gLastX;
    const float yOffset = gLastY - currentY;
    gLastX = currentX;
    gLastY = currentY;

    gCamera.processMouseMovement(xOffset, yOffset);
}

void scrollCallback(GLFWwindow*, double, double yOffset)
{
    gCamera.processMouseScroll(static_cast<float>(yOffset));
}

void processInput(GLFWwindow* window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, true);
    }
    if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS) {
        gCamera.processKeyboard(CameraMovement::Forward, gDeltaTime);
    }
    if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS) {
        gCamera.processKeyboard(CameraMovement::Backward, gDeltaTime);
    }
    if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS) {
        gCamera.processKeyboard(CameraMovement::Left, gDeltaTime);
    }
    if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS) {
        gCamera.processKeyboard(CameraMovement::Right, gDeltaTime);
    }
}

std::filesystem::path findShaderPath(const std::string& fileName)
{
    const std::filesystem::path cwd = std::filesystem::current_path();
    const std::vector<std::filesystem::path> candidates = {
        cwd / "shaders" / fileName,
        cwd / "src" / "shaders" / fileName,
        cwd / "finalProject" / "src" / "shaders" / fileName,
        cwd / ".." / ".." / "finalProject" / "src" / "shaders" / fileName,
    };

    for (const auto& candidate : candidates) {
        if (std::filesystem::exists(candidate)) {
            return candidate;
        }
    }

    throw std::runtime_error("Could not locate shader file: " + fileName);
}
} // namespace

int main()
{
    if (!glfwInit()) {
        std::cerr << "Failed to initialize GLFW.\n";
        return -1;
    }

    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    GLFWwindow* window = glfwCreateWindow(kInitialWidth, kInitialHeight, "PBD Cloth Stage - Step 2.3", nullptr, nullptr);
    if (window == nullptr) {
        std::cerr << "Failed to create GLFW window.\n";
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
    glfwSetCursorPosCallback(window, mouseCallback);
    glfwSetScrollCallback(window, scrollCallback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) {
        std::cerr << "Failed to initialize GLAD.\n";
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }

    glViewport(0, 0, kInitialWidth, kInitialHeight);
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);

    try {
        Shader clothShader(findShaderPath("cloth.vert"), findShaderPath("cloth.frag"));
        Cloth cloth(4.0f, 2.5f, 32, 20);
        ClothRenderer clothRenderer(cloth);

        while (!glfwWindowShouldClose(window)) {
            const float currentFrame = static_cast<float>(glfwGetTime());
            gDeltaTime = currentFrame - gLastFrame;
            gLastFrame = currentFrame;

            processInput(window);

            const float simulationDt = std::clamp(gDeltaTime, 0.0f, kMaxSimulationStep);
            cloth.step(simulationDt);
            clothRenderer.updateVertexBuffer(cloth);

            glClearColor(0.02f, 0.025f, 0.035f, 1.0f);
            glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

            int framebufferWidth = 0;
            int framebufferHeight = 0;
            glfwGetFramebufferSize(window, &framebufferWidth, &framebufferHeight);
            const float aspect = framebufferHeight > 0
                ? static_cast<float>(framebufferWidth) / static_cast<float>(framebufferHeight)
                : 1.0f;

            const glm::mat4 model(1.0f);
            const glm::mat3 normalMatrix = glm::transpose(glm::inverse(glm::mat3(model)));
            const glm::mat4 view = gCamera.viewMatrix();
            const glm::mat4 projection = glm::perspective(glm::radians(gCamera.zoom()), aspect, 0.1f, 100.0f);

            clothShader.use();
            clothShader.setMat4("uModel", model);
            clothShader.setMat3("uNormalMatrix", normalMatrix);
            clothShader.setMat4("uView", view);
            clothShader.setMat4("uProjection", projection);
            clothShader.setVec3("uViewPos", gCamera.position());
            clothShader.setVec3("uLightDir", glm::normalize(glm::vec3(-0.35f, -0.8f, -0.45f)));
            clothShader.setVec3("uBaseColor", glm::vec3(0.58f, 0.62f, 0.68f));

            clothRenderer.draw();

            glfwSwapBuffers(window);
            glfwPollEvents();
        }
    } catch (const std::exception& ex) {
        std::cerr << ex.what() << '\n';
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }

    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
