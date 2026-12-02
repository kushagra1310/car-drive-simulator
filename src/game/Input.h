#pragma once

struct GLFWwindow;
struct GameState;

// Polls the keyboard and applies the player's commands to the game state.
void handleInput(GLFWwindow *window, GameState &state);
