#pragma once

struct GameState;

// Draws the ImGui overlay. Must be called between ImGui::NewFrame and ImGui::Render.
void drawHud(const GameState &state);
