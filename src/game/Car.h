#pragma once

#include <glm/glm.hpp>

// What the driver is asking for this frame (filled by the input module).
struct DriveControls
{
    bool accelerate = false;
    bool reverse = false; // also the brake
    bool steerLeft = false;
    bool steerRight = false;
};

// Kinematic state of the player's car. No rendering code lives here.
//
// Convention: `direction` points out of the car's REAR, and a negative
// `speed` moves the car forward.
class Car
{
public:
    Car();

    void reset();
    void update(const DriveControls &controls);

    glm::vec3 forward() const { return -direction; }
    // Car-local -> world transform (local +Z is the front of the car).
    glm::mat4 modelMatrix() const;

    glm::vec3 position;
    glm::vec3 direction;
    float speed;
    float wheelRotation; // degrees
    float rotationAngle; // degrees about +Y

    bool headlightsOn = false;
    bool braking = false;
};
