#include "game/Car.h"

#include "game/Config.h"

#include <glm/gtc/matrix_transform.hpp>

#include <cmath>

Car::Car() { reset(); }

void Car::reset()
{
    position = glm::vec3(cfg::RING_CENTER_RADIUS, cfg::CAR_RIDE_HEIGHT, 0.0f);
    direction = glm::vec3(0.0f, 0.0f, 1.0f);
    speed = 0.0f;
    wheelRotation = 0.0f;
    rotationAngle = glm::degrees(std::atan2(-direction.x, -direction.z));
}

void Car::update(const DriveControls &in)
{
    if (in.accelerate)
        speed -= 0.001f;
    if (in.reverse)
        speed += 0.001f;
    braking = in.reverse;

    if (std::abs(speed) < 0.0001f)
        speed = 0.0f;
    speed = glm::clamp(speed, -5.0f, 5.0f);

    const float turnSpeed = 0.02f;
    float turn = 0.0f;
    if (in.steerLeft)
        turn += turnSpeed;
    if (in.steerRight)
        turn -= turnSpeed;
    if (turn != 0.0f)
        direction = glm::vec3(glm::rotate(glm::mat4(1.0f), turn, glm::vec3(0, 1, 0)) * glm::vec4(direction, 0.0f));
    direction = glm::normalize(direction);

    speed *= 0.995f;
    position += direction * speed;
    position.y = cfg::CAR_RIDE_HEIGHT;
    rotationAngle = glm::degrees(std::atan2(-direction.x, -direction.z));
    wheelRotation -= speed * 50.0f;
}

glm::mat4 Car::modelMatrix() const
{
    glm::mat4 m = glm::translate(glm::mat4(1.0f), position);
    return glm::rotate(m, glm::radians(rotationAngle), glm::vec3(0.0f, 1.0f, 0.0f));
}
