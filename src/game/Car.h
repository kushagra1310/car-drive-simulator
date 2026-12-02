#pragma once

#include <glm/glm.hpp>

// What the driver is asking for this frame (filled by the input module).
struct DriveControls
{
    bool accelerate = false;
    bool reverse = false; // also the brake while rolling forward
    bool steerLeft = false;
    bool steerRight = false;
};

// Kinematic state of the player's car. No rendering code lives here.
//
// The car's orientation is a single yaw angle (`heading`, radians about +Y);
// heading 0 faces +Z. `speed` is signed along forward(): positive drives
// forward, negative reverses.
class Car
{
public:
    Car();

    void reset();
    void update(const DriveControls &controls, float dt);

    glm::vec3 forward() const;
    // Car-local -> world transform (local +Z is the front of the car).
    glm::mat4 modelMatrix() const;

    glm::vec3 position;
    float heading;       // radians
    float speed;         // units per second
    float wheelRotation; // degrees, wrapped to [0, 360)

    bool headlightsOn = false;
    bool braking = false;
};
