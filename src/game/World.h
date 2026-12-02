#pragma once

#include "game/Collision.h"

#include <glm/glm.hpp>

#include <vector>

class Car;

enum class BuildingMaterial
{
    Brick,
    Wood,
    Glass,
};

struct Building
{
    glm::vec3 position; // centre of the box (y = half height)
    glm::vec3 scale;    // full extents; local +Z faces the world origin
    glm::vec3 color;
    glm::vec3 lightColor;
    BuildingMaterial material;
    float fanSpinFactor; // degrees of blade rotation per unit of global fan speed per second
    float fanAngle;      // current blade angle, degrees in [0, 360)
    float lightPhase;    // phase offset of the swinging roof lamp, radians

    // Unit vector in the ground plane from the building towards the origin.
    glm::vec3 inward() const;
    // Rotation about +Y that turns local +Z into inward().
    float yaw() const;
    OrientedBox footprint() const;
};

struct StreetLight
{
    glm::vec3 position;  // pole base
    glm::vec3 direction; // which way the arm points (towards the road)
};

// Everything needed to draw a roof lamp and to put a camera on it.
// Computed in one place so the render and the Light Cam always agree.
struct RoofLamp
{
    glm::vec3 poleCenter;
    glm::vec3 poleTop;
    glm::vec3 armCenter;
    float armYaw;
    glm::vec3 lightPos;
    glm::vec3 aim; // unit direction the lamp head points (includes the swing)
};

// Static layout plus animated scenery (fans, swinging lamps).
class World
{
public:
    explicit World(unsigned int seed);

    void update(float dt);

    RoofLamp roofLamp(const Building &b, float time) const;

    // True if the car overlaps a wall, building, tree trunk or lamp pole.
    bool collides(const Car &car) const;

    // How much of the segment from `from` to `to` (0..1) is clear of solid
    // scenery: buildings with their roof fittings, the boundary walls and the
    // tree, each grown by `margin`. Obstacles that already contain `from` are
    // ignored. Used to keep chase cameras out of the scenery.
    float clearFraction(const glm::vec3 &from, const glm::vec3 &to, float margin) const;

    std::vector<Building> buildings;
    std::vector<StreetLight> perimeterLights;

    float fanSpeed = 0.01f; // global fan speed, adjusted with Up/Down

private:
    void generateBuildings(unsigned int seed);
    void placePerimeterLights();
};
