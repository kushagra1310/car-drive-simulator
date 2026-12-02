#pragma once

#include "game/GameState.h"

#include <glm/glm.hpp>

struct CameraView
{
    glm::vec3 position;
    glm::mat4 view;
};

// Places the camera for the state's current mode.
//
// The chase cameras (Car Cam and Heli Cam) hang off the car on a "boom".
// When a building, wall or the tree comes between the car and the camera,
// the boom shortens at once and the camera rises, so the view never ends up
// inside the scenery. It eases back out once the way is clear, so passing a
// corner does not make the view jump back and forth.
class CameraRig
{
public:
    CameraView update(const GameState &state, float time, float dt);

private:
    CameraView chase(const World &world, const glm::vec3 &pivot, const glm::vec3 &offset,
                     const glm::vec3 &target, float dt);

    float m_boom = 1.0f;                   // fraction of the full chase distance in use
    bool m_snap = true;                    // jump straight to the fitting length
    CameraMode m_mode = CameraMode::Count; // mode of the previous frame
};
