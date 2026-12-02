#pragma once

#include "game/Car.h"
#include "game/World.h"

enum class CameraMode
{
    Sky = 0,
    Car,
    Ground,
    Light,
    Heli,
    Cinematic,
    Count
};

const char *cameraModeName(CameraMode mode);

// All mutable simulation state, owned by the application and shared by the
// input, simulation, camera, renderer and HUD modules.
struct GameState
{
    explicit GameState(unsigned int seed) : world(seed) {}

    Car car;
    DriveControls controls;
    World world;

    bool gameOver = false;
    bool night = false;

    CameraMode cameraMode = CameraMode::Cinematic;
    int selectedBuilding = 0; // for Ground / Light cam
    float groundCamYaw = 0.0f; // degrees
    float heliCamYaw = 0.0f;   // degrees
};
