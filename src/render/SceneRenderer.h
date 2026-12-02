#pragma once

#include "render/Mesh.h"
#include "render/Shader.h"
#include "render/Texture.h"

#include <glm/glm.hpp>

struct GameState;
struct CameraView;
class Car;
struct Building;
struct StreetLight;

// Owns every GPU resource of the scene and knows how to draw a GameState.
class SceneRenderer
{
public:
    SceneRenderer();

    void render(const GameState &state, const CameraView &camera,
                const glm::mat4 &projection, float time);

private:
    // Per-frame uniforms: camera, fog and every light source.
    void setupFrame(const GameState &state, const CameraView &camera,
                    const glm::mat4 &projection, float time);
    void setupCarLights(const Car &car);

    void drawGround();
    void drawRoads();
    void drawWalls();
    void drawBuildings(const GameState &state);
    void drawRoofFans(const GameState &state);
    void drawRoofLamps(const GameState &state, float time);
    void drawPerimeterLamps(const GameState &state);
    void drawTree(const glm::vec3 &position);
    void drawCar(const Car &car);
    void drawWheel(const Car &car, const glm::mat4 &carModel, const glm::vec3 &offset);
    // Additive halos around the car's lamps, drawn after all opaque geometry.
    void drawLampGlows(const GameState &state, const CameraView &camera, const glm::mat4 &projection);
    void drawGlow(const glm::vec3 &position, const glm::vec3 &aim, const glm::vec3 &cameraPos,
                  const glm::vec3 &color, float radius);

    void setModel(const glm::mat4 &model);
    void setMaterial(const glm::vec3 &color, float specularStrength, float shininess);
    void setLampGlow(bool night, const glm::vec3 &color);
    void drawCube(const glm::mat4 &model);

    Shader m_shader;
    Shader m_glowShader;

    Mesh m_cube;
    Mesh m_cylinder;
    Mesh m_ground;
    Mesh m_ringTrack;
    Mesh m_outerTrack;
    Mesh m_lane;
    Mesh m_quad;

    struct Textures
    {
        Texture brick, wood, glass, grass, asphalt, leaves, bark;
    } m_tex;
};
