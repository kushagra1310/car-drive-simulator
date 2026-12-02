#pragma once

#include <glm/glm.hpp>

struct GameState;

struct CameraView
{
    glm::vec3 position;
    glm::mat4 view;
};

// Builds the view for the state's current camera mode.
CameraView computeCamera(const GameState &state, float time);
