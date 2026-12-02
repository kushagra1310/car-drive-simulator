#include "ui/Hud.h"

#include "game/GameState.h"

#include "imgui.h"

namespace
{
void drawStats(const GameState &s)
{
    ImGui::SetNextWindowPos(ImVec2(10.0f, 10.0f), ImGuiCond_FirstUseEver);
    ImGui::Begin("Simulation Stats", nullptr, ImGuiWindowFlags_AlwaysAutoResize);
    ImGui::Text("Speed:      %5.1f units/s", s.car.speed);
    ImGui::Text("Camera:     %s", cameraModeName(s.cameraMode));
    if (s.cameraMode == CameraMode::Ground || s.cameraMode == CameraMode::Light)
        ImGui::Text("Building:   %d / %d  (B: next)", s.selectedBuilding + 1,
                    static_cast<int>(s.world.buildings.size()));
    ImGui::Text("Day/Night:  %s", s.night ? "Night" : "Day");
    ImGui::Text("Headlights: %s", s.car.headlightsOn ? "On" : "Off");
    ImGui::End();
}

void drawCrashBanner()
{
    const ImGuiViewport *vp = ImGui::GetMainViewport();
    ImGui::SetNextWindowPos(ImVec2(vp->WorkPos.x + vp->WorkSize.x * 0.5f, vp->WorkPos.y + vp->WorkSize.y * 0.3f),
                            ImGuiCond_Always, ImVec2(0.5f, 0.5f));
    ImGui::SetNextWindowBgAlpha(0.75f);
    const ImGuiWindowFlags flags = ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_AlwaysAutoResize |
                                   ImGuiWindowFlags_NoMove | ImGuiWindowFlags_NoSavedSettings |
                                   ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav;
    ImGui::Begin("##crashed", nullptr, flags);
    ImGui::SetWindowFontScale(2.0f);
    ImGui::TextColored(ImVec4(1.0f, 0.25f, 0.25f, 1.0f), "CRASHED!");
    ImGui::SetWindowFontScale(1.0f);
    ImGui::Text("Press SPACE to reset the car");
    ImGui::End();
}
} // namespace

void drawHud(const GameState &s)
{
    drawStats(s);
    if (s.gameOver)
        drawCrashBanner();
}
