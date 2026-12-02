#include "game/Input.h"

#include "game/Config.h"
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

void handleInput(GLFWwindow *window, GameState &s)
{
    static KeyLatch headlightKey(GLFW_KEY_H);
    static KeyLatch nightKey(GLFW_KEY_N);
    static KeyLatch buildingKey(GLFW_KEY_B);

    Car &car = s.car;

    s.controls = DriveControls{};
    if (!s.gameOver)
    {
        s.controls.accelerate = down(window, GLFW_KEY_W);
        s.controls.reverse = down(window, GLFW_KEY_S);
        s.controls.steerLeft = down(window, GLFW_KEY_A);
        s.controls.steerRight = down(window, GLFW_KEY_D);

        if (down(window, GLFW_KEY_UP))
            s.world.fanSpeed += 0.0005f;
        if (down(window, GLFW_KEY_DOWN))
            s.world.fanSpeed -= 0.0005f;
        s.world.fanSpeed = glm::clamp(s.world.fanSpeed, 0.0f, 0.5f);

        if (headlightKey.pressed(window))
            car.headlightsOn = !car.headlightsOn;
        if (nightKey.pressed(window))
            s.night = !s.night;
    }

    if (down(window, GLFW_KEY_SPACE))
    {
        car.reset();
        s.gameOver = false;
    }

    if (s.cameraMode == CameraMode::Ground)
    {
        if (down(window, GLFW_KEY_LEFT))
            s.groundCamYaw += 1.0f;
        if (down(window, GLFW_KEY_RIGHT))
            s.groundCamYaw -= 1.0f;
        s.groundCamYaw = glm::clamp(s.groundCamYaw, -30.0f, 30.0f);
    }

    const float heliRotSpeed = 1.0f;
    if (down(window, GLFW_KEY_LEFT))
        s.heliCamYaw += heliRotSpeed;
    else if (down(window, GLFW_KEY_RIGHT))
        s.heliCamYaw -= heliRotSpeed;
    else
        s.heliCamYaw = glm::mix(s.heliCamYaw, 0.0f, 0.05f);
    s.heliCamYaw = glm::clamp(s.heliCamYaw, -30.0f, 30.0f);

    for (int i = 0; i < static_cast<int>(CameraMode::Count); ++i)
        if (down(window, GLFW_KEY_0 + i))
            s.cameraMode = static_cast<CameraMode>(i);

    if (buildingKey.pressed(window))
        s.selectedBuilding = (s.selectedBuilding + cfg::NUM_BUILDINGS - 1) % cfg::NUM_BUILDINGS;
}
