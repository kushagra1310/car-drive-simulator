#include "game/World.h"

#include "game/Car.h"
#include "game/Config.h"

#include <glm/gtc/constants.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include <cmath>
#include <random>

namespace
{
const glm::vec3 LIGHT_COLORS[] = {
    {1.0f, 0.8f, 0.6f}, // warm
    {0.6f, 0.8f, 1.0f}, // cool
    {1.0f, 1.0f, 0.7f}, // soft white
};
} // namespace

// ---- Building -----------------------------------------------------------------

glm::vec3 Building::inward() const
{
    glm::vec2 d = -glm::normalize(glm::vec2(position.x, position.z));
    return glm::vec3(d.x, 0.0f, d.y);
}

float Building::yaw() const
{
    glm::vec3 in = inward();
    return std::atan2(in.x, in.z);
}

OrientedBox Building::footprint() const
{
    return OrientedBox::fromForward(position, inward(), scale.x / 2.0f, scale.z / 2.0f);
}

// ---- World ----------------------------------------------------------------------

World::World(unsigned int seed)
{
    generateBuildings(seed);
    placePerimeterLights();
}

void World::generateBuildings(unsigned int seed)
{
    std::mt19937 rng(seed);
    auto randInt = [&rng](int lo, int hi) { return std::uniform_int_distribution<int>(lo, hi)(rng); };
    auto rand01 = [&rng]() { return std::uniform_real_distribution<float>(0.0f, 1.0f)(rng); };

    const float gap = glm::radians(cfg::BUILDING_GAP_DEGREES);
    const float arcPerBuilding = (glm::two_pi<float>() - gap) / cfg::NUM_BUILDINGS;

    buildings.clear();
    for (int i = 0; i < cfg::NUM_BUILDINGS; ++i)
    {
        const float angle = gap / 2.0f + (i + 0.5f) * arcPerBuilding;

        Building b;
        const int floors = randInt(1, 3);
        b.scale = glm::vec3(4.0f + randInt(0, 2), floors * cfg::FLOOR_HEIGHT, 4.0f + randInt(0, 2));

        // Near face sits a fixed clearance outside the ring track.
        const float r = cfg::RING_OUTER_RADIUS + cfg::BUILDING_TRACK_CLEARANCE + b.scale.z / 2.0f;
        b.position = glm::vec3(r * std::cos(angle), b.scale.y / 2.0f, r * std::sin(angle));

        b.material = static_cast<BuildingMaterial>(randInt(0, 2));
        b.color = glm::vec3(rand01(), rand01(), rand01());
        b.lightColor = LIGHT_COLORS[randInt(0, 2)];
        // Each fan spins at a slightly different rate (same range as before).
        b.fanSpinFactor = 100.0f * (50.0f + 200.0f * (0.01f + randInt(0, 99) / 10000.0f));
        b.fanAngle = 0.0f;
        b.lightPhase = rand01() * glm::two_pi<float>();

        buildings.push_back(b);
    }
}

void World::placePerimeterLights()
{
    const float offX = cfg::OUTER_HALF_WIDTH + cfg::PERIMETER_LIGHT_OFFSET;
    const float offZ = cfg::OUTER_HALF_DEPTH + cfg::PERIMETER_LIGHT_OFFSET;
    const float spreadX = cfg::OUTER_HALF_WIDTH / 2.0f;
    const float spreadZ = cfg::OUTER_HALF_DEPTH / 2.0f;

    perimeterLights = {
        // +Z edge, arms point -Z
        {{spreadX, 0.0f, offZ}, {0.0f, 0.0f, -1.0f}},
        {{-spreadX, 0.0f, offZ}, {0.0f, 0.0f, -1.0f}},
        // -Z edge, arms point +Z
        {{spreadX, 0.0f, -offZ}, {0.0f, 0.0f, 1.0f}},
        {{-spreadX, 0.0f, -offZ}, {0.0f, 0.0f, 1.0f}},
        // +X edge, arms point -X
        {{offX, 0.0f, spreadZ}, {-1.0f, 0.0f, 0.0f}},
        {{offX, 0.0f, -spreadZ}, {-1.0f, 0.0f, 0.0f}},
        // -X edge, arms point +X
        {{-offX, 0.0f, spreadZ}, {1.0f, 0.0f, 0.0f}},
        {{-offX, 0.0f, -spreadZ}, {1.0f, 0.0f, 0.0f}},
    };
}

void World::update(float dt)
{
    // Integrate each fan separately and wrap, instead of multiplying an
    // ever-growing global angle (which loses float precision over time).
    for (Building &b : buildings)
        b.fanAngle = std::fmod(b.fanAngle + dt * fanSpeed * b.fanSpinFactor, 360.0f);
}

RoofLamp World::roofLamp(const Building &b, float time) const
{
    const glm::vec3 in = b.inward();

    RoofLamp lamp;
    // Building local +Z is `in`, so its half extent along `in` is scale.z / 2.
    lamp.poleCenter = b.position + in * (b.scale.z * 0.5f - cfg::ROOF_POLE_INSET);
    lamp.poleCenter.y = b.scale.y + cfg::ROOF_POLE_HEIGHT / 2.0f;
    lamp.poleTop = lamp.poleCenter + glm::vec3(0.0f, cfg::ROOF_POLE_HEIGHT / 2.0f - 0.04f, 0.0f);
    lamp.armCenter = lamp.poleTop + in * (cfg::ROOF_ARM_LENGTH / 2.0f);
    lamp.armYaw = std::atan2(in.x, in.z);
    lamp.lightPos = lamp.poleTop + in * cfg::ROOF_ARM_LENGTH;

    // Aim at the centre line of the ring, then swing side to side.
    const glm::vec3 target = -in * cfg::RING_CENTER_RADIUS;
    const glm::vec3 baseAim = glm::normalize(target - lamp.lightPos);
    const float swing = cfg::ROOF_LAMP_SWING_DEGREES * std::sin(time * cfg::ROOF_LAMP_SWING_RATE + b.lightPhase);
    const glm::mat4 swingRot = glm::rotate(glm::mat4(1.0f), glm::radians(swing), glm::vec3(0, 1, 0));
    lamp.aim = glm::normalize(glm::vec3(swingRot * glm::vec4(baseAim, 0.0f)));
    return lamp;
}

bool World::collides(const Car &car) const
{
    const OrientedBox carBox =
        OrientedBox::fromForward(car.position, car.forward(), cfg::CAR_HALF_WIDTH, cfg::CAR_HALF_LENGTH);

    // Inner faces of the boundary walls.
    const float halfWall = cfg::WALL_THICKNESS / 2.0f;
    if (leavesRegion(carBox, cfg::WORLD_MIN_X + halfWall, cfg::WORLD_MAX_X - halfWall,
                     cfg::WORLD_MIN_Z + halfWall, cfg::WORLD_MAX_Z - halfWall))
        return true;

    for (const Building &b : buildings)
        if (overlaps(carBox, b.footprint(), cfg::COLLISION_EPSILON))
            return true;

    const OrientedBox trunk =
        OrientedBox::axisAligned(cfg::TREE_POSITION, cfg::TREE_TRUNK_HALF, cfg::TREE_TRUNK_HALF);
    if (overlaps(carBox, trunk, cfg::COLLISION_EPSILON))
        return true;

    for (const StreetLight &pl : perimeterLights)
    {
        const OrientedBox pole =
            OrientedBox::axisAligned(pl.position, cfg::PERIMETER_POLE_HALF, cfg::PERIMETER_POLE_HALF);
        if (overlaps(carBox, pole, cfg::COLLISION_EPSILON))
            return true;
    }
    return false;
}
