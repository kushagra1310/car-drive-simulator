#include "ui/Hud.h"

#include "game/GameState.h"

#include "imgui.h"

void drawHud(const GameState &s)
{
    ImGui::Begin("Simulation Stats");
    ImGui::Text("Car Speed: %f", -s.car.speed);
    ImGui::Text("Day/Night: %s", s.night ? "Night" : "Day");
    ImGui::Text("Headlights: %s", s.car.headlightsOn ? "On" : "Off");
    ImGui::End();
}
