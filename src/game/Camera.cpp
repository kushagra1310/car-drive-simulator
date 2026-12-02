#include "game/Camera.h"

#include "game/Config.h"

#include <glm/gtc/matrix_transform.hpp>

#include <cmath>

namespace
{
constexpr glm::vec3 WORLD_UP(0.0f, 1.0f, 0.0f);

// Chase cameras pivot on a point just above the car's roof.
constexpr float PIVOT_HEIGHT = 1.0f;
// How high a fully pulled-in chase camera rises, so it looks down past the
// car instead of into the back of its cabin.
constexpr float BOOM_LIFT = 2.5f;
// Rate (1/s) at which a shortened boom extends again once it is clear.
constexpr float BOOM_RETURN_RATE = 3.0f;

// A chase camera before obstacles are taken into account.
struct ChaseRig
{
    glm::vec3 pivot;  // point on the car the boom hangs from
    glm::vec3 offset; // from the pivot to the camera at full length
    glm::vec3 target; // where the camera looks
};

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

glm::vec3 chasePivot(const Car &car)
{
    return car.position + glm::vec3(0.0f, PIVOT_HEIGHT, 0.0f);
}

ChaseRig carCam(const Car &car)
{
    // Low behind the car, looking past it down the road.
    glm::vec3 eye = car.position - 5.5f * car.forward() + glm::vec3(0.0f, 1.8f, 0.0f);
    glm::vec3 target = car.position + 4.0f * car.forward() + glm::vec3(0.0f, 0.4f, 0.0f);
    return {chasePivot(car), eye - chasePivot(car), target};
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

ChaseRig heliCam(const GameState &s)
{
    // High behind the car, swung around it by Left/Right.
    glm::vec3 behind = rotateY(-7.0f * s.car.forward(), s.heliCamYaw);
    glm::vec3 eye = s.car.position + glm::vec3(0.0f, 4.0f, 0.0f) + behind;
    return {chasePivot(s.car), eye - chasePivot(s.car), s.car.position};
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

CameraView CameraRig::update(const GameState &state, float time, float dt)
{
    // A freshly selected chase camera starts at whatever length fits,
    // rather than easing out from the previous mode's.
    if (state.cameraMode != m_mode)
        m_snap = true;
    m_mode = state.cameraMode;

    switch (state.cameraMode)
    {
    case CameraMode::Sky: return skyCam();
    case CameraMode::Ground: return groundCam(state);
    case CameraMode::Light: return lightCam(state, time);
    case CameraMode::Car:
    case CameraMode::Heli:
    {
        const ChaseRig rig = state.cameraMode == CameraMode::Car ? carCam(state.car) : heliCam(state);
        return chase(state.world, rig.pivot, rig.offset, rig.target, dt);
    }
    case CameraMode::Cinematic:
    case CameraMode::Count: break;
    }
    return cinematicCam(state.car, time);
}

CameraView CameraRig::chase(const World &world, const glm::vec3 &pivot, const glm::vec3 &offset,
                            const glm::vec3 &target, float dt)
{
    const float clear = world.clearFraction(pivot, pivot + offset, cfg::CAMERA_CLEARANCE);

    // Pull in at once, so scenery never comes between the camera and the
    // car; let out gradually.
    if (m_snap || clear <= m_boom)
        m_boom = clear;
    else
        m_boom += (clear - m_boom) * (1.0f - std::exp(-BOOM_RETURN_RATE * dt));
    m_snap = false;

    glm::vec3 eye = pivot + offset * m_boom;

    // The shorter the boom, the higher the camera, up to BOOM_LIFT. The
    // climb is checked too, in case it would reach into the tree's canopy.
    const glm::vec3 lift = WORLD_UP * (BOOM_LIFT * (1.0f - m_boom));
    eye += lift * world.clearFraction(eye, eye + lift, cfg::CAMERA_CLEARANCE);

    return lookAt(eye, target);
}
