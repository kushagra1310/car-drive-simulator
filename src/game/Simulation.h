#pragma once

struct GameState;

// Advances the car and animated scenery by one frame and resolves crashes.
void stepSimulation(GameState &state, float dt);
