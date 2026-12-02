#include "game/Car.h"

#include "game/Config.h"

#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <cmath>

Car::Car() { reset(); }

void Car::reset()
{
    // On the ring's centre line, facing -Z (counter-clockwise seen from above).
    position = glm::vec3(cfg::RING_CENTER_RADIUS, cfg::CAR_RIDE_HEIGHT, 0.0f);
    heading = glm::pi<float>();
    speed = 0.0f;
    wheelRotation = 0.0f;
    braking = false;
}

void Car::update(const DriveControls &in, float dt)
{
    // Throttle / reverse
    if (in.accelerate)
        speed += cfg::CAR_ACCELERATION * dt;
    if (in.reverse)
        speed -= cfg::CAR_ACCELERATION * dt;
    braking = in.reverse;

    // Rolling resistance, frame-rate independent
    speed *= std::exp(-cfg::CAR_DRAG * dt);
    speed = glm::clamp(speed, -cfg::CAR_MAX_REVERSE_SPEED, cfg::CAR_MAX_FORWARD_SPEED);
    if (!in.accelerate && !in.reverse && std::abs(speed) < cfg::CAR_STOP_SPEED)
        speed = 0.0f;

    // Steering: a car cannot turn on the spot, and steering reverses with
    // the direction of travel.
    const float steerInput = (in.steerLeft ? 1.0f : 0.0f) - (in.steerRight ? 1.0f : 0.0f);
    const float grip = glm::clamp(speed / cfg::CAR_FULL_STEER_SPEED, -1.0f, 1.0f);
    heading += steerInput * grip * cfg::CAR_TURN_RATE * dt;
    heading = std::remainder(heading, glm::two_pi<float>());

    position += forward() * speed * dt;
    position.y = cfg::CAR_RIDE_HEIGHT;

    // Roll the wheels without slipping.
    wheelRotation += glm::degrees(speed * dt / cfg::CAR_WHEEL_RADIUS);
    wheelRotation = std::fmod(wheelRotation, 360.0f);
    if (wheelRotation < 0.0f)
        wheelRotation += 360.0f;
}

glm::vec3 Car::forward() const
{
    return glm::vec3(std::sin(heading), 0.0f, std::cos(heading));
}

glm::mat4 Car::modelMatrix() const
{
    glm::mat4 m = glm::translate(glm::mat4(1.0f), position);
    return glm::rotate(m, heading, glm::vec3(0.0f, 1.0f, 0.0f));
}
