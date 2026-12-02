#include "render/SceneRenderer.h"

#include "game/Camera.h"
#include "game/Config.h"
#include "game/GameState.h"
#include "render/Geometry.h"
#include "core/Paths.h"

#include <glad/glad.h>
#include <glm/gtc/matrix_transform.hpp>

#include <cmath>
#include <string>

namespace
{
constexpr glm::vec3 UP(0.0f, 1.0f, 0.0f);

glm::mat4 translate(const glm::vec3 &t) { return glm::translate(glm::mat4(1.0f), t); }

// Sky and fog share one colour so distant ground melts into the sky.
struct Atmosphere
{
    glm::vec3 sky;
    float fogNear;
    float fogFar;
};
constexpr Atmosphere DAY{{0.5f, 0.7f, 0.9f}, 60.0f, 200.0f};
constexpr Atmosphere NIGHT{{0.05f, 0.08f, 0.15f}, 15.0f, 150.0f};
static_assert(DAY.fogFar < cfg::CAMERA_FAR && NIGHT.fogFar < cfg::CAMERA_FAR,
              "fog must be opaque before the far clip plane");

// Car lamps in car-local space (+Z is the front). The headlight positions are
// also where the headlight spot lights start.
constexpr glm::vec3 HEADLIGHTS[2] = {{0.7f, 0.1f, 1.95f}, {-0.7f, 0.1f, 1.95f}};
constexpr glm::vec3 TAILLIGHTS[2] = {{0.7f, 0.1f, -1.95f}, {-0.7f, 0.1f, -1.95f}};
constexpr glm::vec3 LAMP_SIZE(0.4f, 0.15f, 0.11f);

std::string pointLight(int i, const char *field)
{
    return "pointLights[" + std::to_string(i) + "]." + field;
}

std::string spotLight(int i, const char *field)
{
    return "spotLights[" + std::to_string(i) + "]." + field;
}
} // namespace

SceneRenderer::SceneRenderer()
    : m_shader(assetPath("shaders/scene.vert"), assetPath("shaders/scene.frag")),
      m_glowShader(assetPath("shaders/glow.vert"), assetPath("shaders/glow.frag")),
      m_cube(geometry::cuboid(1.0f, 1.0f, 1.0f)),
      m_cylinder(geometry::cylinder(0.5f, 0.3f, 20)),
      m_ground(geometry::groundPlane(cfg::GROUND_HALF_SIZE)),
      m_ringTrack(geometry::ringTrack(cfg::RING_INNER_RADIUS, cfg::RING_OUTER_RADIUS, cfg::RING_SEGMENTS,
                                      cfg::ROAD_DASH_PERIOD)),
      m_outerTrack(geometry::roundedRectTrack(cfg::OUTER_HALF_WIDTH, cfg::OUTER_HALF_DEPTH, cfg::ROAD_WIDTH,
                                              cfg::OUTER_CORNER_RADIUS, cfg::OUTER_CORNER_SEGMENTS,
                                              cfg::ROAD_DASH_PERIOD)),
      // The lane starts where its edges meet the ring's curved outer edge (no
      // grass gap) and overlaps both roads slightly so it covers their edge
      // lines across the junction mouths.
      m_lane(geometry::straightRoad(
          std::sqrt(cfg::RING_OUTER_RADIUS * cfg::RING_OUTER_RADIUS - 0.25f * cfg::ROAD_WIDTH * cfg::ROAD_WIDTH) - 0.1f,
          cfg::OUTER_INNER_EDGE_X + 0.1f, cfg::ROAD_WIDTH)),
      m_quad(geometry::quad()),
      m_tex{Texture(assetPath("textures/brick.jpg")), Texture(assetPath("textures/wood.jpg")),
            Texture(assetPath("textures/glass.jpg")), Texture(assetPath("textures/grass.jpg")),
            Texture(assetPath("textures/asphalt.jpg")), Texture(assetPath("textures/leaves.jpg")),
            Texture(assetPath("textures/bark.jpg"))}
{
    m_shader.use();
    m_shader.setInt("texture1", 0);
    m_shader.setFloat("dashPeriod", cfg::ROAD_DASH_PERIOD);
}

// ---- helpers ----------------------------------------------------------------

void SceneRenderer::setModel(const glm::mat4 &model)
{
    m_shader.setMat4("model", model);
    // Inverse-transpose keeps normals perpendicular under non-uniform scale.
    m_shader.setMat3("normalMatrix", glm::transpose(glm::inverse(glm::mat3(model))));
}

void SceneRenderer::setMaterial(const glm::vec3 &color, float specularStrength, float shininess)
{
    m_shader.setVec4("ourColour", glm::vec4(color, 1.0f));
    m_shader.setFloat("specularStrength", specularStrength);
    m_shader.setFloat("shininess", shininess);
}

void SceneRenderer::setLampGlow(bool night, const glm::vec3 &color)
{
    // A lamp that is lighting the scene should look lit itself.
    m_shader.setBool("useEmission", night);
    m_shader.setVec3("emissionColor", color);
}

void SceneRenderer::drawCube(const glm::mat4 &model)
{
    setModel(model);
    m_cube.draw();
}

// ---- frame --------------------------------------------------------------------

void SceneRenderer::render(const GameState &s, const CameraView &camera,
                           const glm::mat4 &projection, float time)
{
    const Atmosphere &atmo = s.night ? NIGHT : DAY;
    glClearColor(atmo.sky.r, atmo.sky.g, atmo.sky.b, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    m_shader.use();
    setupFrame(s, camera, projection, time);

    m_shader.setBool("useTexture", false);
    m_shader.setBool("isRoad", false);
    m_shader.setBool("isBuilding", false);
    m_shader.setBool("useEmission", false);
    m_shader.setVec2("uvScale", glm::vec2(1.0f));

    drawRoofLamps(s, time);
    drawPerimeterLamps(s);
    drawGround();
    drawCar(s.car);
    drawRoads();
    drawWalls();
    drawBuildings(s);
    drawRoofFans(s);
    drawTree(cfg::TREE_POSITION);

    drawLampGlows(s, camera, projection);
}

void SceneRenderer::setupFrame(const GameState &s, const CameraView &camera,
                               const glm::mat4 &projection, float time)
{
    m_shader.setMat4("view", camera.view);
    m_shader.setMat4("projection", projection);
    m_shader.setVec3("viewPos", camera.position);

    m_shader.setBool("isNight", s.night);
    const Atmosphere &atmo = s.night ? NIGHT : DAY;
    m_shader.setVec3("fogColor", atmo.sky);
    m_shader.setFloat("fogNear", atmo.fogNear);
    m_shader.setFloat("fogFar", atmo.fogFar);

    // Sun / moon
    m_shader.setVec3("dirLight.direction", -0.2f, -1.0f, -0.3f);
    if (s.night)
    {
        m_shader.setVec3("dirLight.ambient", 0.01f, 0.01f, 0.02f);
        m_shader.setVec3("dirLight.diffuse", 0.05f, 0.05f, 0.1f);
        m_shader.setVec3("dirLight.specular", 0.05f, 0.05f, 0.1f);
    }
    else
    {
        m_shader.setVec3("dirLight.ambient", 0.3f, 0.3f, 0.3f);
        m_shader.setVec3("dirLight.diffuse", 0.8f, 0.8f, 0.7f);
        m_shader.setVec3("dirLight.specular", 0.2f, 0.2f, 0.2f);
    }

    // Street lights only shine at night.
    const float intensity = s.night ? 1.0f : 0.0f;
    int index = 0;
    for (const Building &b : s.world.buildings)
    {
        if (index >= cfg::MAX_POINT_LIGHTS)
            break;
        const RoofLamp lamp = s.world.roofLamp(b, time);
        m_shader.setVec3(pointLight(index, "position"), lamp.lightPos);
        m_shader.setVec3(pointLight(index, "ambient"), 0.01f * b.lightColor * intensity);
        m_shader.setVec3(pointLight(index, "diffuse"), 0.5f * b.lightColor * intensity);
        m_shader.setVec3(pointLight(index, "specular"), glm::vec3(2.0f * intensity));
        m_shader.setFloat(pointLight(index, "constant"), 1.0f);
        m_shader.setFloat(pointLight(index, "linear"), 0.03f);
        m_shader.setFloat(pointLight(index, "quadratic"), 0.01f);
        ++index;
    }
    for (const StreetLight &pl : s.world.perimeterLights)
    {
        if (index >= cfg::MAX_POINT_LIGHTS)
            break;
        const glm::vec3 lightPos = glm::vec3(pl.position.x, cfg::PERIMETER_POLE_HEIGHT - 0.05f, pl.position.z) +
                                   pl.direction * cfg::PERIMETER_ARM_LENGTH;
        m_shader.setVec3(pointLight(index, "position"), lightPos);
        m_shader.setVec3(pointLight(index, "ambient"), glm::vec3(0.01f) * intensity);
        m_shader.setVec3(pointLight(index, "diffuse"), glm::vec3(1.0f, 0.9f, 0.6f) * intensity);
        m_shader.setVec3(pointLight(index, "specular"), glm::vec3(1.0f) * intensity);
        m_shader.setFloat(pointLight(index, "constant"), 1.0f);
        m_shader.setFloat(pointLight(index, "linear"), 0.04f);
        m_shader.setFloat(pointLight(index, "quadratic"), 0.012f);
        ++index;
    }
    m_shader.setInt("numPointLights", index);

    setupCarLights(s.car);
}

void SceneRenderer::setupCarLights(const Car &car)
{
    const glm::mat4 model = car.modelMatrix();
    const glm::vec3 aim = glm::normalize(car.forward());
    const glm::vec3 beam = car.headlightsOn ? glm::vec3(1.0f, 1.0f, 0.9f) * 2.0f : glm::vec3(0.0f);

    for (int i = 0; i < 2; ++i)
    {
        m_shader.setVec3(spotLight(i, "position"), glm::vec3(model * glm::vec4(HEADLIGHTS[i], 1.0f)));
        m_shader.setVec3(spotLight(i, "direction"), aim);
        m_shader.setFloat(spotLight(i, "cutOff"), std::cos(glm::radians(15.0f)));
        m_shader.setFloat(spotLight(i, "outerCutOff"), std::cos(glm::radians(25.0f)));
        m_shader.setFloat(spotLight(i, "constant"), 1.0f);
        m_shader.setFloat(spotLight(i, "linear"), 0.045f);
        m_shader.setFloat(spotLight(i, "quadratic"), 0.0075f);
        m_shader.setVec3(spotLight(i, "ambient"), glm::vec3(0.0f));
        m_shader.setVec3(spotLight(i, "diffuse"), beam);
        m_shader.setVec3(spotLight(i, "specular"), glm::vec3(1.0f));
    }
}

// ---- static scenery -------------------------------------------------------------

void SceneRenderer::drawGround()
{
    setModel(translate(glm::vec3(0.0f, -0.05f, 0.0f)));
    setMaterial(glm::vec3(0.02f, 0.47f, 0.03f), 0.0f, 8.0f);
    m_shader.setBool("useTexture", true);
    m_shader.setVec2("uvScale", glm::vec2(0.5f)); // ground UVs are world units: one tile per 2 units
    m_tex.grass.bind();
    m_ground.draw();
    m_shader.setVec2("uvScale", glm::vec2(1.0f));
    m_shader.setBool("useTexture", false);
}

void SceneRenderer::drawRoads()
{
    setModel(glm::mat4(1.0f));
    setMaterial(glm::vec3(0.1f, 0.1f, 0.12f), 0.2f, 4.0f);
    m_shader.setBool("isRoad", true);
    m_shader.setBool("useTexture", true);
    m_tex.asphalt.bind();
    m_ringTrack.draw();
    m_outerTrack.draw();
    m_lane.draw();
    m_shader.setBool("useTexture", false);
    m_shader.setBool("isRoad", false);
}

void SceneRenderer::drawWalls()
{
    setMaterial(glm::vec3(0.6f), 0.2f, 16.0f);

    const float h = cfg::WALL_HEIGHT;
    const float t = cfg::WALL_THICKNESS;
    const float lenX = cfg::WORLD_MAX_X - cfg::WORLD_MIN_X;
    const float lenZ = cfg::WORLD_MAX_Z - cfg::WORLD_MIN_Z;

    drawCube(glm::scale(translate({cfg::WORLD_MIN_X, h / 2, 0.0f}), {t, h, lenZ}));
    drawCube(glm::scale(translate({cfg::WORLD_MAX_X, h / 2, 0.0f}), {t, h, lenZ}));
    drawCube(glm::scale(translate({0.0f, h / 2, cfg::WORLD_MAX_Z}), {lenX, h, t}));
    drawCube(glm::scale(translate({0.0f, h / 2, cfg::WORLD_MIN_Z}), {lenX, h, t}));
}

void SceneRenderer::drawBuildings(const GameState &s)
{
    m_shader.setBool("isBuilding", true);
    m_shader.setBool("useTexture", true);

    for (size_t i = 0; i < s.world.buildings.size(); ++i)
    {
        const Building &b = s.world.buildings[i];
        glm::mat4 model = glm::rotate(translate(b.position), b.yaw(), UP);
        model = glm::scale(model, b.scale);

        setMaterial(b.color, 0.1f, 8.0f); // matte
        m_shader.setVec3("buildingScale", b.scale);
        m_shader.setFloat("buildingSeed", static_cast<float>(i));

        switch (b.material)
        {
        case BuildingMaterial::Brick: m_tex.brick.bind(); break;
        case BuildingMaterial::Wood: m_tex.wood.bind(); break;
        case BuildingMaterial::Glass: m_tex.glass.bind(); break;
        }
        drawCube(model);
    }

    m_shader.setBool("isBuilding", false);
    m_shader.setBool("useTexture", false);
}

void SceneRenderer::drawRoofFans(const GameState &s)
{
    const int bladeCount = 4;
    const float bladeLength = 1.2f;
    const float bladeWidth = 0.18f;

    for (const Building &b : s.world.buildings)
    {
        glm::mat4 stand = glm::rotate(translate(b.position), b.yaw(), UP);
        stand = glm::translate(stand, glm::vec3(0.0f, b.scale.y / 2.0f + 0.25f, 0.0f));
        setMaterial(glm::vec3(0.3f), 0.1f, 8.0f);
        drawCube(glm::scale(stand, glm::vec3(0.6f, 0.5f, 0.6f)));

        const glm::vec3 hubPos = b.position + glm::vec3(0.0f, b.scale.y / 2.0f + 0.6f, 0.0f);
        setMaterial(glm::vec3(0.3f), 0.5f, 32.0f);
        drawCube(glm::scale(translate(hubPos), glm::vec3(0.25f, 0.15f, 0.25f)));

        setMaterial(glm::vec3(0.6f), 0.3f, 16.0f);
        for (int i = 0; i < bladeCount; ++i)
        {
            float angle = b.fanAngle + i * (360.0f / bladeCount);
            glm::mat4 blade = glm::rotate(translate(hubPos), glm::radians(angle), UP);
            blade = glm::translate(blade, glm::vec3(0.0f, 0.0f, bladeLength * 0.5f));
            drawCube(glm::scale(blade, glm::vec3(bladeWidth, 0.03f, bladeLength)));
        }
    }
}

void SceneRenderer::drawRoofLamps(const GameState &s, float time)
{
    for (const Building &b : s.world.buildings)
    {
        const RoofLamp lamp = s.world.roofLamp(b, time);

        setMaterial(glm::vec3(0.2f), 0.1f, 8.0f);
        drawCube(glm::scale(translate(lamp.poleCenter), glm::vec3(0.08f, cfg::ROOF_POLE_HEIGHT, 0.08f)));

        setMaterial(glm::vec3(0.25f), 0.1f, 8.0f);
        glm::mat4 arm = glm::rotate(translate(lamp.armCenter), lamp.armYaw, UP);
        drawCube(glm::scale(arm, glm::vec3(0.06f, 0.06f, cfg::ROOF_ARM_LENGTH)));

        // Orient the lamp head along its aim direction.
        const glm::vec3 right = glm::normalize(glm::cross(UP, lamp.aim));
        const glm::vec3 up = glm::cross(lamp.aim, right);
        glm::mat4 rot(1.0f);
        rot[0] = glm::vec4(right, 0.0f);
        rot[1] = glm::vec4(up, 0.0f);
        rot[2] = glm::vec4(lamp.aim, 0.0f);

        setMaterial(b.lightColor * 1.5f, 0.1f, 8.0f);
        setLampGlow(s.night, b.lightColor);
        drawCube(glm::scale(translate(lamp.lightPos) * rot, glm::vec3(0.2f, 0.2f, 0.4f)));
        m_shader.setBool("useEmission", false);
    }
}

void SceneRenderer::drawPerimeterLamps(const GameState &s)
{
    const float poleH = cfg::PERIMETER_POLE_HEIGHT;
    const float armLen = cfg::PERIMETER_ARM_LENGTH;

    for (const StreetLight &pl : s.world.perimeterLights)
    {
        const glm::vec3 poleCenter(pl.position.x, poleH / 2.0f, pl.position.z);

        setMaterial(glm::vec3(0.2f), 0.1f, 8.0f);
        drawCube(glm::scale(translate(poleCenter), glm::vec3(0.1f, poleH, 0.1f)));

        setMaterial(glm::vec3(0.25f), 0.1f, 8.0f);
        glm::vec3 armCenter = poleCenter + glm::vec3(0.0f, poleH / 2.0f, 0.0f) + pl.direction * (armLen / 2.0f);
        glm::mat4 arm = glm::rotate(translate(armCenter), std::atan2(pl.direction.x, pl.direction.z), UP);
        drawCube(glm::scale(arm, glm::vec3(0.07f, 0.07f, armLen)));

        const glm::vec3 lampColor(1.0f, 0.95f, 0.7f);
        setMaterial(lampColor, 0.1f, 8.0f);
        setLampGlow(s.night, lampColor);
        glm::vec3 headPos = glm::vec3(pl.position.x, poleH - 0.05f, pl.position.z) + pl.direction * armLen;
        drawCube(glm::scale(translate(headPos), glm::vec3(0.25f, 0.15f, 0.4f)));
        m_shader.setBool("useEmission", false);
    }
}

void SceneRenderer::drawTree(const glm::vec3 &position)
{
    m_shader.setBool("useTexture", true);

    m_tex.bark.bind();
    setMaterial(glm::vec3(1.0f), 0.0f, 2.0f);
    glm::mat4 trunk = translate(position + glm::vec3(0.0f, 2.0f, 0.0f));
    trunk = glm::rotate(trunk, glm::radians(90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
    setModel(glm::scale(trunk, glm::vec3(1.5f, 1.5f, 14.0f)));
    m_cylinder.draw();

    m_tex.leaves.bind();
    setMaterial(glm::vec3(1.0f), 0.05f, 2.0f);
    drawCube(glm::scale(translate(position + glm::vec3(0.0f, 3.5f, 0.0f)), glm::vec3(4.0f, 2.0f, 4.0f)));
    glm::mat4 mid = glm::rotate(translate(position + glm::vec3(0.0f, 5.0f, 0.0f)), glm::radians(45.0f), UP);
    drawCube(glm::scale(mid, glm::vec3(2.8f, 2.0f, 2.8f)));
    drawCube(glm::scale(translate(position + glm::vec3(0.0f, 6.5f, 0.0f)), glm::vec3(1.8f)));

    m_shader.setBool("useTexture", false);
}

// ---- car ----------------------------------------------------------------------------

void SceneRenderer::drawCar(const Car &car)
{
    const glm::mat4 model = car.modelMatrix();
    const glm::vec3 paint(0.6f, 0.05f, 0.05f);
    auto part = [&](const glm::vec3 &offset, const glm::vec3 &size) {
        drawCube(glm::scale(glm::translate(model, offset), size));
    };

    // Body and cabin
    setMaterial(paint, 1.5f, 64.0f);
    part({0.0f, 0.0f, 0.0f}, {2.0f, 0.5f, 4.0f});
    setMaterial(glm::vec3(0.05f), 2.0f, 128.0f);
    part({0.0f, 0.5f, -0.2f}, {1.6f, 0.45f, 2.0f});

    // Headlights (front, local +Z): pale glass when off, glowing when on.
    // The halo around them is drawn later, in drawLampGlows().
    if (car.headlightsOn)
    {
        setMaterial(glm::vec3(1.0f, 1.0f, 0.9f), 0.0f, 128.0f);
        m_shader.setBool("useEmission", true);
        m_shader.setVec3("emissionColor", 1.5f, 1.5f, 1.2f);
    }
    else
    {
        setMaterial(glm::vec3(0.55f, 0.55f, 0.5f), 1.5f, 64.0f);
    }
    for (const glm::vec3 &lamp : HEADLIGHTS)
        part(lamp, LAMP_SIZE);

    // Tail lights (rear), brighter while braking
    m_shader.setBool("useEmission", true);
    m_shader.setVec3("emissionColor", car.braking ? glm::vec3(2.5f, 0.0f, 0.0f) : glm::vec3(0.6f, 0.0f, 0.0f));
    setMaterial(glm::vec3(1.0f, 0.1f, 0.1f), 0.0f, 128.0f);
    for (const glm::vec3 &lamp : TAILLIGHTS)
        part(lamp, LAMP_SIZE);
    m_shader.setBool("useEmission", false);

    // Spoiler
    setMaterial(glm::vec3(0.1f), 0.0f, 128.0f);
    part({0.6f, 0.4f, -1.7f}, {0.05f, 0.3f, 0.1f});
    part({-0.6f, 0.4f, -1.7f}, {0.05f, 0.3f, 0.1f});
    setMaterial(paint, 0.0f, 128.0f);
    part({0.0f, 0.55f, -1.8f}, {1.8f, 0.05f, 0.3f});

    drawWheel(car, model, {0.85f, -0.2f, 1.2f});
    drawWheel(car, model, {-0.85f, -0.2f, 1.2f});
    drawWheel(car, model, {0.85f, -0.2f, -1.2f});
    drawWheel(car, model, {-0.85f, -0.2f, -1.2f});
}

void SceneRenderer::drawWheel(const Car &car, const glm::mat4 &carModel, const glm::vec3 &offset)
{
    // Spinning wheel frame: local X is the axle.
    glm::mat4 wheel = glm::translate(carModel, offset);
    wheel = glm::rotate(wheel, glm::radians(car.wheelRotation), glm::vec3(1.0f, 0.0f, 0.0f));
    // The cylinder mesh's axis is Z; turn it onto the axle.
    const glm::mat4 alongAxle = glm::rotate(wheel, glm::radians(90.0f), UP);

    // Tyre: radius 0.4 (= cfg::CAR_WHEEL_RADIUS), width 0.24.
    setMaterial(glm::vec3(0.05f), 0.1f, 4.0f);
    setModel(glm::scale(alongAxle, glm::vec3(0.8f)));
    m_cylinder.draw();

    // Rim: radius 0.25, slightly wider than the tyre so it shows on both faces.
    setMaterial(glm::vec3(0.7f), 2.0f, 64.0f);
    setModel(glm::scale(alongAxle, glm::vec3(0.5f, 0.5f, 0.87f)));
    m_cylinder.draw();

    // Two crossed spokes standing proud of the rim make the spin visible.
    setMaterial(glm::vec3(0.15f), 0.5f, 32.0f);
    drawCube(glm::scale(wheel, glm::vec3(0.27f, 0.06f, 0.44f)));
    drawCube(glm::scale(wheel, glm::vec3(0.27f, 0.44f, 0.06f)));
}

// ---- lamp glows -----------------------------------------------------------------

void SceneRenderer::drawLampGlows(const GameState &s, const CameraView &camera, const glm::mat4 &projection)
{
    const Car &car = s.car;
    const bool headlights = car.headlightsOn;
    const bool tailGlow = car.braking || s.night;
    if (!headlights && !tailGlow)
        return;

    const Atmosphere &atmo = s.night ? NIGHT : DAY;
    m_glowShader.use();
    m_glowShader.setMat4("view", camera.view);
    m_glowShader.setMat4("projection", projection);
    m_glowShader.setFloat("fogNear", atmo.fogNear);
    m_glowShader.setFloat("fogFar", atmo.fogFar);
    m_glowShader.setFloat("pull", 0.4f);

    // Additive and depth-tested, but without writing depth so overlapping
    // halos all show and nothing drawn later is hidden behind a halo.
    glEnable(GL_BLEND);
    glBlendFunc(GL_ONE, GL_ONE);
    glDepthMask(GL_FALSE);

    const glm::mat4 model = car.modelMatrix();
    const glm::vec3 forward = car.forward();
    auto world = [&](const glm::vec3 &local) { return glm::vec3(model * glm::vec4(local, 1.0f)); };

    if (headlights)
    {
        // The halo is what makes a lamp read as "on"; it is much stronger at
        // night, when it is the brightest thing in view.
        const glm::vec3 color = glm::vec3(1.0f, 0.95f, 0.8f) * (s.night ? 1.0f : 0.45f);
        const float radius = s.night ? 1.4f : 0.6f;
        for (const glm::vec3 &lamp : HEADLIGHTS)
            drawGlow(world(lamp), forward, camera.position, color, radius);
    }
    if (tailGlow)
    {
        const float strength = car.braking ? (s.night ? 0.8f : 0.5f) : 0.4f;
        const glm::vec3 color = glm::vec3(1.0f, 0.08f, 0.04f) * strength;
        const float radius = car.braking ? 0.7f : 0.5f;
        for (const glm::vec3 &lamp : TAILLIGHTS)
            drawGlow(world(lamp), -forward, camera.position, color, radius);
    }

    glDepthMask(GL_TRUE);
    glDisable(GL_BLEND);
    m_shader.use();
}

void SceneRenderer::drawGlow(const glm::vec3 &position, const glm::vec3 &aim, const glm::vec3 &cameraPos,
                             const glm::vec3 &color, float radius)
{
    // A lamp only glows towards the side it faces: full strength when seen
    // head-on, fading out as the camera moves round to its side.
    const float facing = glm::dot(aim, glm::normalize(cameraPos - position));
    const float t = glm::clamp((facing - 0.05f) / 0.45f, 0.0f, 1.0f);
    const float weight = t * t * (3.0f - 2.0f * t);
    if (weight <= 0.0f)
        return;

    m_glowShader.setVec3("center", position);
    m_glowShader.setFloat("radius", radius);
    m_glowShader.setVec3("color", color * weight);
    m_quad.draw();
}
