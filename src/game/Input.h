#pragma once

struct GLFWwindow;
struct GameState;

// Polls the keyboard and applies the player's commands to the game state.
// `dt` is the frame time in seconds, used for held-key rates.
void handleInput(GLFWwindow *window, GameState &state, float dt);
