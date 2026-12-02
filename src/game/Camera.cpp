#include "game/Camera.h"

#include "game/GameState.h"

#include <glm/gtc/matrix_transform.hpp>

#include <cmath>

namespace
{
constexpr glm::vec3 WORLD_UP(0.0f, 1.0f, 0.0f);

glm::vec3 rotateY(const glm::vec3 &v, float degrees)
{
    return glm::vec3(glm::rotate(glm::mat4(1.0f), glm::radians(degrees), WORLD_UP) * glm::vec4(v, 0.0f));
}

CameraView lookAt(const glm::vec3 &eye, const glm::vec3 &target, const glm::vec3 &up = WORLD_UP)
{
    return {eye, glm::lookAt(eye, target, up)};
}

CameraView skyCam()
{
    // Straight down; world up is parallel to the view direction, so use -Z
    // as the screen's up instead of nudging the eye off-axis.
    return lookAt(glm::vec3(0.0f, 60.0f, 0.0f), glm::vec3(0.0f), glm::vec3(0.0f, 0.0f, -1.0f));
}

CameraView carCam(const Car &car)
{
    // Chase camera: low behind the car, looking past it down the road.
    glm::vec3 eye = car.position - 5.5f * car.forward() + glm::vec3(0.0f, 1.8f, 0.0f);
    glm::vec3 target = car.position + 4.0f * car.forward() + glm::vec3(0.0f, 0.4f, 0.0f);
    return lookAt(eye, target);
}

CameraView groundCam(const GameState &s)
{
    const Building &b = s.world.buildings[s.selectedBuilding];
    // Just in front of the building's road-facing wall.
    glm::vec3 eye = b.position + b.inward() * (b.scale.z / 2.0f + 0.5f);
    eye.y = b.scale.y / 2.0f + 1.0f;
    glm::vec3 dir = rotateY(glm::normalize(-eye), s.groundCamYaw);
    return lookAt(eye, eye + dir);
}

CameraView lightCam(const GameState &s, float time)
{
    const Building &b = s.world.buildings[s.selectedBuilding];
    const RoofLamp lamp = s.world.roofLamp(b, time);
    glm::vec3 eye = lamp.lightPos + lamp.aim * 0.3f - glm::vec3(0.0f, 0.2f, 0.0f);
    glm::vec3 right = glm::normalize(glm::cross(WORLD_UP, lamp.aim));
    glm::vec3 up = glm::cross(lamp.aim, right);
    return lookAt(eye, eye + lamp.aim, up);
}

CameraView heliCam(const GameState &s)
{
    glm::vec3 behind = rotateY(-7.0f * s.car.forward(), s.heliCamYaw);
    glm::vec3 eye = s.car.position + glm::vec3(0.0f, 4.0f, 0.0f) + behind;
    return lookAt(eye, s.car.position);
}

CameraView cinematicCam(const Car &car, float time)
{
    const float orbitSpeed = 0.15f;
    const float orbitRadius = 35.0f;
    glm::vec3 eye(std::sin(time * orbitSpeed) * orbitRadius,
                  25.0f + std::sin(time * 0.1f) * 10.0f,
                  std::cos(time * orbitSpeed) * orbitRadius);
    return lookAt(eye, car.position);
}
} // namespace

const char *cameraModeName(CameraMode mode)
{
    switch (mode)
    {
    case CameraMode::Sky: return "Sky Cam";
    case CameraMode::Car: return "Car Cam";
    case CameraMode::Ground: return "Ground Cam";
    case CameraMode::Light: return "Light Cam";
    case CameraMode::Heli: return "Heli Cam";
    case CameraMode::Cinematic: return "Cinematic Cam";
    case CameraMode::Count: break;
    }
    return "Unknown";
}

CameraView computeCamera(const GameState &state, float time)
{
    switch (state.cameraMode)
    {
    case CameraMode::Sky: return skyCam();
    case CameraMode::Car: return carCam(state.car);
    case CameraMode::Ground: return groundCam(state);
    case CameraMode::Light: return lightCam(state, time);
    case CameraMode::Heli: return heliCam(state);
    case CameraMode::Cinematic:
    case CameraMode::Count: break;
    }
    return cinematicCam(state.car, time);
}
