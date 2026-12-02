#include "app/App.h"

#include "game/Camera.h"
#include "game/Config.h"
#include "game/GameState.h"
#include "game/Input.h"
#include "game/Simulation.h"
#include "render/SceneRenderer.h"
#include "ui/Hud.h"

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/gtc/matrix_transform.hpp>

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#include <algorithm>
#include <ctime>
#include <stdexcept>

App::App()
{
    if (!glfwInit())
        throw std::runtime_error("Failed to initialize GLFW");
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);
    glfwWindowHint(GLFW_SAMPLES, 4);

    m_window = glfwCreateWindow(cfg::WINDOW_WIDTH, cfg::WINDOW_HEIGHT, cfg::WINDOW_TITLE, nullptr, nullptr);
    if (!m_window)
    {
        glfwTerminate();
        throw std::runtime_error("Failed to create GLFW window");
    }
    glfwMakeContextCurrent(m_window);
    glfwSwapInterval(1);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        glfwDestroyWindow(m_window);
        glfwTerminate();
        throw std::runtime_error("Failed to initialize GLAD");
    }

    glEnable(GL_MULTISAMPLE);
    glEnable(GL_DEPTH_TEST);

    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGui::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(m_window, true);
    ImGui_ImplOpenGL3_Init("#version 330 core");
    m_imguiReady = true;
}

App::~App()
{
    if (m_imguiReady)
    {
        ImGui_ImplOpenGL3_Shutdown();
        ImGui_ImplGlfw_Shutdown();
        ImGui::DestroyContext();
    }
    if (m_window)
        glfwDestroyWindow(m_window);
    glfwTerminate();
}

void App::run()
{
    GameState state(static_cast<unsigned int>(std::time(nullptr)));
    SceneRenderer renderer;
    CameraRig cameraRig;

    float lastTime = static_cast<float>(glfwGetTime());

    while (!glfwWindowShouldClose(m_window))
    {
        const float time = static_cast<float>(glfwGetTime());
        const float dt = std::min(time - lastTime, cfg::MAX_FRAME_TIME);
        lastTime = time;

        glfwPollEvents();

        // 1. Update the simulation, 2. place the camera on the *new* state, 3. draw.
        handleInput(m_window, state, dt);
        stepSimulation(state, dt);

        // The framebuffer can differ from the requested window size (HiDPI,
        // decorations, user resizing), so query it every frame.
        int fbWidth = 0, fbHeight = 0;
        glfwGetFramebufferSize(m_window, &fbWidth, &fbHeight);
        if (fbWidth == 0 || fbHeight == 0)
        {
            // Minimised: nothing to draw and no vsync'd swap to pace the loop.
            glfwWaitEvents();
            continue;
        }
        glViewport(0, 0, fbWidth, fbHeight);

        const CameraView camera = cameraRig.update(state, time, dt);
        const glm::mat4 projection = glm::perspective(
            glm::radians(cfg::CAMERA_FOV_DEGREES), static_cast<float>(fbWidth) / fbHeight,
            cfg::CAMERA_NEAR, cfg::CAMERA_FAR);

        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();
        drawHud(state);

        renderer.render(state, camera, projection, time);

        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(m_window);
    }
}
