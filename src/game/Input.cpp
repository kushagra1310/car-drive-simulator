#include "game/Input.h"

#include "game/GameState.h"

#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <cmath>

namespace
{
bool down(GLFWwindow *w, int key) { return glfwGetKey(w, key) == GLFW_PRESS; }

// Detects the frame on which a key goes from released to pressed.
class KeyLatch
{
public:
    explicit KeyLatch(int key) : m_key(key) {}
    bool pressed(GLFWwindow *w)
    {
        bool now = down(w, m_key);
        bool edge = now && !m_last;
        m_last = now;
        return edge;
    }

private:
    int m_key;
    bool m_last = false;
};

} // namespace

void handleInput(GLFWwindow *window, GameState &s, float dt)
{
    static KeyLatch headlightKey(GLFW_KEY_H);
    static KeyLatch nightKey(GLFW_KEY_N);
    static KeyLatch buildingKey(GLFW_KEY_B);

    if (down(window, GLFW_KEY_ESCAPE))
        glfwSetWindowShouldClose(window, GLFW_TRUE);

    // ---- Driving (disabled after a crash until the car is reset) ----
    s.controls = DriveControls{};
    if (!s.gameOver)
    {
        s.controls.accelerate = down(window, GLFW_KEY_W);
        s.controls.reverse = down(window, GLFW_KEY_S);
        s.controls.steerLeft = down(window, GLFW_KEY_A);
        s.controls.steerRight = down(window, GLFW_KEY_D);
    }
    if (down(window, GLFW_KEY_SPACE))
    {
        s.car.reset();
        s.gameOver = false;
    }

    // ---- Toggles and scenery: always available ----
    if (headlightKey.pressed(window))
        s.car.headlightsOn = !s.car.headlightsOn;
    if (nightKey.pressed(window))
        s.night = !s.night;

    const float fanRate = 0.03f; // per second
    if (down(window, GLFW_KEY_UP))
        s.world.fanSpeed += fanRate * dt;
    if (down(window, GLFW_KEY_DOWN))
        s.world.fanSpeed -= fanRate * dt;
    s.world.fanSpeed = glm::clamp(s.world.fanSpeed, 0.0f, 0.5f);

    // ---- Cameras ----
    for (int i = 0; i < static_cast<int>(CameraMode::Count); ++i)
        if (down(window, GLFW_KEY_0 + i))
            s.cameraMode = static_cast<CameraMode>(i);

    if (buildingKey.pressed(window))
        s.selectedBuilding = (s.selectedBuilding + 1) % static_cast<int>(s.world.buildings.size());

    // Left/Right pan the Ground Cam, or swing the Heli Cam around the car.
    const float camPanRate = 60.0f; // degrees per second
    const float pan = ((down(window, GLFW_KEY_LEFT) ? 1.0f : 0.0f) - (down(window, GLFW_KEY_RIGHT) ? 1.0f : 0.0f));
    if (s.cameraMode == CameraMode::Ground)
        s.groundCamYaw = glm::clamp(s.groundCamYaw + pan * camPanRate * dt, -30.0f, 30.0f);

    if (s.cameraMode == CameraMode::Heli && pan != 0.0f)
        s.heliCamYaw = glm::clamp(s.heliCamYaw + pan * camPanRate * dt, -30.0f, 30.0f);
    else
        s.heliCamYaw *= std::exp(-3.0f * dt); // ease back behind the car
}
