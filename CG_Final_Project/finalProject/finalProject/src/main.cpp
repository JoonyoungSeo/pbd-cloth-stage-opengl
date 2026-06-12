#include <glad/glad.h>
#include <GLFW/glfw3.h>

#include <imgui.h>
#include <backends/imgui_impl_glfw.h>
#include <backends/imgui_impl_opengl3.h>

#include "core/Camera.h"
#include "core/Shader.h"
#include "rendering/ClothRenderer.h"
#include "rendering/StageRenderer.h"
#include "simulation/Cloth.h"

#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <algorithm>
#include <cmath>
#include <filesystem>
#include <iostream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
constexpr int kInitialWidth = 1280;
constexpr int kInitialHeight = 720;
constexpr float kMaxSimulationStep = 1.0f / 30.0f;
constexpr const char* kWindowTitle = "PBD Cloth Stage - Transparent Cloth and Lighting";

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

void mouseCallback(GLFWwindow* window, double xPos, double yPos)
{
    const float currentX = static_cast<float>(xPos);
    const float currentY = static_cast<float>(yPos);

    const ImGuiIO* io = ImGui::GetCurrentContext() != nullptr ? &ImGui::GetIO() : nullptr;
    const bool cameraMouseActive =
        glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS &&
        (io == nullptr || !io->WantCaptureMouse);

    if (!cameraMouseActive) {
        gFirstMouse = true;
        gLastX = currentX;
        gLastY = currentY;
        return;
    }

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
    const ImGuiIO* io = ImGui::GetCurrentContext() != nullptr ? &ImGui::GetIO() : nullptr;
    if (io != nullptr && io->WantCaptureMouse) {
        return;
    }

    gCamera.processMouseScroll(static_cast<float>(yOffset));
}

void processInput(GLFWwindow* window)
{
    if (glfwGetKey(window, GLFW_KEY_ESCAPE) == GLFW_PRESS) {
        glfwSetWindowShouldClose(window, true);
    }

    const ImGuiIO* io = ImGui::GetCurrentContext() != nullptr ? &ImGui::GetIO() : nullptr;
    if (io != nullptr && io->WantCaptureKeyboard) {
        return;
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
    if (glfwGetKey(window, GLFW_KEY_E) == GLFW_PRESS) {
        gCamera.processKeyboard(CameraMovement::Up, gDeltaTime);
    }
    if (glfwGetKey(window, GLFW_KEY_Q) == GLFW_PRESS) {
        gCamera.processKeyboard(CameraMovement::Down, gDeltaTime);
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

    GLFWwindow* window = glfwCreateWindow(kInitialWidth, kInitialHeight, kWindowTitle, nullptr, nullptr);
    if (window == nullptr) {
        std::cerr << "Failed to create GLFW window.\n";
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSetFramebufferSizeCallback(window, framebufferSizeCallback);
    glfwSetCursorPosCallback(window, mouseCallback);
    glfwSetScrollCallback(window, scrollCallback);
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_NORMAL);

    if (!gladLoadGLLoader(reinterpret_cast<GLADloadproc>(glfwGetProcAddress))) {
        std::cerr << "Failed to initialize GLAD.\n";
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }

    glViewport(0, 0, kInitialWidth, kInitialHeight);
    glEnable(GL_DEPTH_TEST);
    glDisable(GL_CULL_FACE);

    bool imguiInitialized = false;
    auto shutdownImGui = [&imguiInitialized]() {
        if (!imguiInitialized) {
            return;
        }
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
        imguiInitialized = false;
    };

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    imguiInitialized = true;
    ImGuiIO& io = ImGui::GetIO();
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    ImGui::StyleColorsDark();

    if (!ImGui_ImplGlfw_InitForOpenGL(window, true) || !ImGui_ImplOpenGL3_Init("#version 330")) {
        std::cerr << "Failed to initialize Dear ImGui.\n";
        shutdownImGui();
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }

    try {
        Shader clothShader(findShaderPath("cloth.vert"), findShaderPath("cloth.frag"));
        Shader stageShader(findShaderPath("stage.vert"), findShaderPath("stage.frag"));
        Shader emissiveShader(findShaderPath("emissive.vert"), findShaderPath("emissive.frag"));
        Shader lightConeShader(findShaderPath("light_cone.vert"), findShaderPath("light_cone.frag"));
        Cloth cloth(4.0f, 2.5f, 32, 20);
        ClothRenderer clothRenderer(cloth);
        StageRenderer stageRenderer;
        int solverIterations = cloth.solverIterations();
        float damping = cloth.damping();
        float windStrength = cloth.windStrength();
        bool floorCollisionEnabled = cloth.floorCollisionEnabled();
        bool sphereCollisionEnabled = cloth.sphereCollisionEnabled();
        bool transparentCloth = true;
        float opacity = 0.48f;
        bool depthWriteEnabled = false;
        bool triangleSortingEnabled = true;
        bool rimLightEnabled = true;
        float rimPower = 2.2f;
        float rimIntensity = 0.85f;
        bool spotlightEnabled = true;
        float spotlightIntensity = 4.2f;
        float spotlightEdgePower = 1.65f;
        float emissionIntensity = 1.35f;
        bool floorScatterEnabled = true;
        float floorScatterIntensity = 0.32f;
        float floorScatterFalloff = 1.15f;
        bool lightConeEnabled = true;
        float lightConeAlpha = 0.014f;
        float lightConeIntensity = 1.45f;

        auto applyConcertLook = [&]() {
            solverIterations = 12;
            damping = 0.990f;
            windStrength = 2.4f;
            transparentCloth = true;
            opacity = 0.48f;
            depthWriteEnabled = false;
            triangleSortingEnabled = true;
            rimLightEnabled = true;
            rimPower = 2.2f;
            rimIntensity = 0.85f;
            spotlightEnabled = true;
            spotlightIntensity = 4.2f;
            spotlightEdgePower = 1.65f;
            emissionIntensity = 1.35f;
            floorScatterEnabled = true;
            floorScatterIntensity = 0.32f;
            floorScatterFalloff = 1.15f;
            lightConeEnabled = true;
            lightConeAlpha = 0.014f;
            lightConeIntensity = 1.45f;
        };

        auto applyLowIteration = [&]() {
            solverIterations = 1;
            damping = 0.990f;
            windStrength = 2.4f;
            transparentCloth = true;
            opacity = 0.48f;
            depthWriteEnabled = false;
            triangleSortingEnabled = true;
            rimLightEnabled = true;
            rimPower = 2.2f;
            rimIntensity = 0.85f;
            spotlightEnabled = true;
            spotlightIntensity = 4.2f;
            spotlightEdgePower = 1.65f;
            emissionIntensity = 1.35f;
            floorScatterEnabled = true;
            floorScatterIntensity = 0.32f;
            floorScatterFalloff = 1.15f;
            lightConeEnabled = true;
            lightConeAlpha = 0.014f;
            lightConeIntensity = 1.45f;
        };

        auto applyStrongWind = [&]() {
            solverIterations = 12;
            damping = 0.988f;
            windStrength = 5.5f;
            transparentCloth = true;
            opacity = 0.48f;
            depthWriteEnabled = false;
            triangleSortingEnabled = true;
            rimLightEnabled = true;
            rimPower = 2.2f;
            rimIntensity = 0.85f;
            spotlightEnabled = true;
            spotlightIntensity = 4.2f;
            spotlightEdgePower = 1.65f;
            emissionIntensity = 1.35f;
            floorScatterEnabled = true;
            floorScatterIntensity = 0.32f;
            floorScatterFalloff = 1.15f;
            lightConeEnabled = true;
            lightConeAlpha = 0.014f;
            lightConeIntensity = 1.45f;
        };

        auto applyOpaqueBaseline = [&]() {
            solverIterations = 12;
            windStrength = 2.4f;
            transparentCloth = false;
            opacity = 1.0f;
            depthWriteEnabled = true;
            triangleSortingEnabled = false;
            rimLightEnabled = false;
            spotlightEdgePower = 1.65f;
            floorScatterEnabled = false;
            lightConeEnabled = false;
        };

        while (!glfwWindowShouldClose(window)) {
            const float currentFrame = static_cast<float>(glfwGetTime());
            gDeltaTime = currentFrame - gLastFrame;
            gLastFrame = currentFrame;

            const bool cameraMouseActive =
                glfwGetMouseButton(window, GLFW_MOUSE_BUTTON_RIGHT) == GLFW_PRESS &&
                !ImGui::GetIO().WantCaptureMouse;
            glfwSetInputMode(window, GLFW_CURSOR, cameraMouseActive ? GLFW_CURSOR_DISABLED : GLFW_CURSOR_NORMAL);
            if (!cameraMouseActive) {
                gFirstMouse = true;
            }

            processInput(window);

            ImGui_ImplOpenGL3_NewFrame();
            ImGui_ImplGlfw_NewFrame();
            ImGui::NewFrame();

            const ImGuiViewport* viewport = ImGui::GetMainViewport();
            const float panelWidth = 380.0f;
            ImGui::SetNextWindowPos(
                ImVec2(viewport->WorkPos.x + viewport->WorkSize.x - panelWidth - 16.0f, viewport->WorkPos.y + 16.0f),
                ImGuiCond_Always);
            ImGui::SetNextWindowSize(ImVec2(panelWidth, 0.0f), ImGuiCond_Always);

            ImGui::Begin("PBD Cloth Controls", nullptr, ImGuiWindowFlags_NoCollapse | ImGuiWindowFlags_NoSavedSettings);
            ImGui::PushItemWidth(205.0f);
            ImGui::Text("Presets");
            if (ImGui::Button("Concert Look", ImVec2(170.0f, 0.0f))) {
                applyConcertLook();
            }
            ImGui::SameLine();
            if (ImGui::Button("Opaque Base", ImVec2(170.0f, 0.0f))) {
                applyOpaqueBaseline();
            }
            if (ImGui::Button("Low Iteration", ImVec2(170.0f, 0.0f))) {
                applyLowIteration();
            }
            ImGui::SameLine();
            if (ImGui::Button("Strong Wind", ImVec2(170.0f, 0.0f))) {
                applyStrongWind();
            }
            ImGui::Separator();
            ImGui::Text("Simulation");
            ImGui::SliderInt("Solver Iterations", &solverIterations, 1, 32);
            ImGui::SliderFloat("Damping", &damping, 0.950f, 0.999f, "%.3f");
            ImGui::SliderFloat("Wind Strength", &windStrength, 0.0f, 8.0f, "%.2f");
            ImGui::Separator();
            ImGui::Text("Collision");
            ImGui::Checkbox("Floor Collision", &floorCollisionEnabled);
            ImGui::Checkbox("Sphere Collision", &sphereCollisionEnabled);
            ImGui::Separator();
            ImGui::Text("Rendering");
            ImGui::Checkbox("Transparent Cloth", &transparentCloth);
            ImGui::SliderFloat("Opacity", &opacity, 0.15f, 1.0f, "%.2f");
            ImGui::Checkbox("Depth Write", &depthWriteEnabled);
            ImGui::Checkbox("Triangle Sorting", &triangleSortingEnabled);
            ImGui::Checkbox("Rim Light", &rimLightEnabled);
            ImGui::SliderFloat("Rim Power", &rimPower, 0.5f, 6.0f, "%.2f");
            ImGui::SliderFloat("Rim Intensity", &rimIntensity, 0.0f, 2.0f, "%.2f");
            ImGui::Separator();
            ImGui::Text("Stage");
            ImGui::Checkbox("Spotlight", &spotlightEnabled);
            ImGui::SliderFloat("Spot Intensity", &spotlightIntensity, 0.0f, 10.0f, "%.2f");
            ImGui::SliderFloat("Spot Edge Power", &spotlightEdgePower, 0.60f, 3.00f, "%.2f");
            ImGui::SliderFloat("Line Emission", &emissionIntensity, 0.0f, 3.0f, "%.2f");
            ImGui::Checkbox("Floor Scatter", &floorScatterEnabled);
            ImGui::SliderFloat("Scatter Amount", &floorScatterIntensity, 0.0f, 1.2f, "%.2f");
            ImGui::SliderFloat("Scatter Falloff", &floorScatterFalloff, 0.2f, 4.0f, "%.2f");
            ImGui::Checkbox("Light Cone", &lightConeEnabled);
            ImGui::SliderFloat("Cone Alpha", &lightConeAlpha, 0.0f, 0.45f, "%.2f");
            ImGui::SliderFloat("Cone Intensity", &lightConeIntensity, 0.0f, 3.0f, "%.2f");
            ImGui::Separator();
            ImGui::Text("Particles: %zu", cloth.particles().size());
            ImGui::Text("Triangles: %zu", cloth.indices().size() / 3);
            ImGui::Text("FPS: %.1f", ImGui::GetIO().Framerate);
            ImGui::TextWrapped("WASD move, Q/E vertical, hold right mouse button to rotate camera");
            ImGui::PopItemWidth();
            ImGui::End();

            cloth.setSolverIterations(solverIterations);
            cloth.setDamping(damping);
            cloth.setWindStrength(windStrength);
            cloth.setFloorCollisionEnabled(floorCollisionEnabled);
            cloth.setSphereCollisionEnabled(sphereCollisionEnabled);

            const float simulationDt = std::clamp(gDeltaTime, 0.0f, kMaxSimulationStep);
            cloth.step(simulationDt);
            clothRenderer.updateVertexBuffer(cloth);
            if (transparentCloth && triangleSortingEnabled) {
                clothRenderer.updateTriangleOrder(cloth, gCamera.position(), gCamera.front());
            } else {
                clothRenderer.restoreTriangleOrder(cloth);
            }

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
            const glm::vec3 spotPosition(-1.8f, 3.2f, 2.8f);
            const glm::vec3 spotTarget(0.0f, -0.65f, -0.8f);
            const glm::vec3 spotDirection = glm::normalize(spotTarget - spotPosition);
            const glm::vec3 coneBaseCenter(0.0f, -1.02f, -0.8f);

            stageShader.use();
            stageShader.setMat4("uModel", model);
            stageShader.setMat3("uNormalMatrix", normalMatrix);
            stageShader.setMat4("uView", view);
            stageShader.setMat4("uProjection", projection);
            stageShader.setVec3("uSpotPosition", spotPosition);
            stageShader.setVec3("uSpotDirection", spotDirection);
            stageShader.setVec3("uSpotTarget", spotTarget);
            stageShader.setVec3("uSpotColor", glm::vec3(0.72f, 0.86f, 1.0f));
            stageShader.setFloat("uSpotIntensity", spotlightIntensity);
            stageShader.setFloat("uSpotInnerCutoff", std::cos(glm::radians(14.0f)));
            stageShader.setFloat("uSpotOuterCutoff", std::cos(glm::radians(58.0f)));
            stageShader.setFloat("uSpotEdgePower", spotlightEdgePower);
            stageShader.setFloat("uSpotLightEnabled", spotlightEnabled ? 1.0f : 0.0f);
            stageShader.setFloat("uFloorScatterEnabled", floorScatterEnabled ? 1.0f : 0.0f);
            stageShader.setFloat("uFloorScatterIntensity", floorScatterIntensity);
            stageShader.setFloat("uFloorScatterFalloff", floorScatterFalloff);
            stageRenderer.drawFloor();

            emissiveShader.use();
            emissiveShader.setMat4("uModel", model);
            emissiveShader.setMat4("uView", view);
            emissiveShader.setMat4("uProjection", projection);
            emissiveShader.setFloat("uEmissionIntensity", emissionIntensity);
            stageRenderer.drawLightStrips();

            clothShader.use();
            clothShader.setMat4("uModel", model);
            clothShader.setMat3("uNormalMatrix", normalMatrix);
            clothShader.setMat4("uView", view);
            clothShader.setMat4("uProjection", projection);
            clothShader.setVec3("uViewPos", gCamera.position());
            clothShader.setVec3("uLightDir", glm::normalize(glm::vec3(-0.35f, -0.8f, -0.45f)));
            clothShader.setVec3("uBaseColor", glm::vec3(0.58f, 0.62f, 0.68f));
            clothShader.setFloat("uOpacity", transparentCloth ? opacity : 1.0f);
            clothShader.setFloat("uRimLightEnabled", rimLightEnabled ? 1.0f : 0.0f);
            clothShader.setFloat("uRimPower", rimPower);
            clothShader.setFloat("uRimIntensity", rimIntensity);

            if (transparentCloth) {
                glEnable(GL_BLEND);
                glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
                glDepthMask(depthWriteEnabled ? GL_TRUE : GL_FALSE);
            } else {
                glDisable(GL_BLEND);
                glDepthMask(GL_TRUE);
            }
            clothRenderer.draw();
            glDepthMask(GL_TRUE);
            glDisable(GL_BLEND);

            if (lightConeEnabled) {
                lightConeShader.use();
                lightConeShader.setMat4("uModel", model);
                lightConeShader.setMat4("uView", view);
                lightConeShader.setMat4("uProjection", projection);
                lightConeShader.setVec3("uViewPos", gCamera.position());
                lightConeShader.setVec3("uConeApex", spotPosition);
                lightConeShader.setVec3("uConeBaseCenter", coneBaseCenter);
                lightConeShader.setFloat("uConeRadius", 1.55f);
                lightConeShader.setFloat("uConeAlpha", lightConeAlpha);
                lightConeShader.setFloat("uConeIntensity", lightConeIntensity);

                glEnable(GL_BLEND);
                glBlendFunc(GL_SRC_ALPHA, GL_ONE);
                glDepthMask(GL_FALSE);
                stageRenderer.drawLightCone();
                glDepthMask(GL_TRUE);
                glDisable(GL_BLEND);
            }

            ImGui::Render();
            ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

            glfwSwapBuffers(window);
            glfwPollEvents();
        }
    } catch (const std::exception& ex) {
        std::cerr << ex.what() << '\n';
        shutdownImGui();
        glfwDestroyWindow(window);
        glfwTerminate();
        return -1;
    }

    shutdownImGui();
    glfwDestroyWindow(window);
    glfwTerminate();
    return 0;
}
