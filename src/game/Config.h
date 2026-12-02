#pragma once

#include <glm/glm.hpp>

// Every tunable constant of the simulation lives here so that rendering,
// collision and camera code agree on the same numbers.
namespace cfg
{
// ---- Window -----------------------------------------------------------------
inline constexpr int WINDOW_WIDTH = 800;
inline constexpr int WINDOW_HEIGHT = 800;
inline constexpr const char *WINDOW_TITLE = "Car Drive Simulator";

// ---- Camera projection --------------------------------------------------------
inline constexpr float CAMERA_FOV_DEGREES = 45.0f;
inline constexpr float CAMERA_NEAR = 0.1f;
// Must exceed the fog end distances in SceneRenderer so geometry is fully
// fogged out before the far plane clips it.
inline constexpr float CAMERA_FAR = 250.0f;
// Closest a chase camera may get to buildings, walls and the tree.
inline constexpr float CAMERA_CLEARANCE = 0.3f;

// ---- World bounds (the walls stand on these lines) --------------------------
inline constexpr float WORLD_MIN_X = -25.0f;
inline constexpr float WORLD_MAX_X = 25.0f;
inline constexpr float WORLD_MIN_Z = -25.0f;
inline constexpr float WORLD_MAX_Z = 25.0f;
inline constexpr float WALL_HEIGHT = 5.0f;
inline constexpr float WALL_THICKNESS = 1.0f;
inline constexpr float GROUND_HALF_SIZE = 300.0f;

// ---- Roads ------------------------------------------------------------------
inline constexpr float ROAD_WIDTH = 4.0f;
// Centre-line dash period in road widths (dash + gap = 6 world units).
inline constexpr float ROAD_DASH_PERIOD = 1.5f;

// Inner circular track
inline constexpr float RING_INNER_RADIUS = 6.0f;
inline constexpr float RING_OUTER_RADIUS = 10.0f;
inline constexpr float RING_CENTER_RADIUS = (RING_INNER_RADIUS + RING_OUTER_RADIUS) / 2.0f;
inline constexpr int RING_SEGMENTS = 100;

// Outer rounded-rectangle track (half extents are of its outer edge)
inline constexpr float OUTER_ROAD_MARGIN = 2.0f;
inline constexpr float OUTER_CORNER_RADIUS = 6.0f;
inline constexpr int OUTER_CORNER_SEGMENTS = 20;
inline constexpr float OUTER_HALF_WIDTH = WORLD_MAX_X - OUTER_ROAD_MARGIN;
inline constexpr float OUTER_HALF_DEPTH = WORLD_MAX_Z - OUTER_ROAD_MARGIN;
inline constexpr float OUTER_INNER_EDGE_X = OUTER_HALF_WIDTH - ROAD_WIDTH;

// ---- Buildings around the ring ----------------------------------------------
inline constexpr int NUM_BUILDINGS = 5;
inline constexpr float BUILDING_GAP_DEGREES = 40.0f; // left free around +X for the connecting lane
inline constexpr float BUILDING_TRACK_CLEARANCE = 0.3f;
inline constexpr float FLOOR_HEIGHT = 4.0f;
// Fan and lamp pole stand this far above the roof.
inline constexpr float ROOF_FITTINGS_HEIGHT = 1.0f;

// Roof-mounted lamp on each building
inline constexpr float ROOF_POLE_HEIGHT = 1.0f;
inline constexpr float ROOF_POLE_INSET = 0.2f;
inline constexpr float ROOF_ARM_LENGTH = 1.5f;
inline constexpr float ROOF_LAMP_SWING_DEGREES = 15.0f;
inline constexpr float ROOF_LAMP_SWING_RATE = 0.7f;

// ---- Perimeter street lights ------------------------------------------------
inline constexpr float PERIMETER_POLE_HEIGHT = 4.0f;
inline constexpr float PERIMETER_POLE_HALF = 0.05f; // pole is 0.1 wide
inline constexpr float PERIMETER_ARM_LENGTH = 1.5f;
inline constexpr float PERIMETER_LIGHT_OFFSET = 0.5f; // outside the outer road edge

// ---- Lighting ---------------------------------------------------------------
// Must match NR_POINT_LIGHTS in assets/shaders/scene.frag.
inline constexpr int MAX_POINT_LIGHTS = 13;

// ---- Tree in the infield ----------------------------------------------------
inline constexpr glm::vec3 TREE_POSITION(0.0f, 0.0f, 0.0f);
inline constexpr float TREE_TRUNK_HALF = 0.75f;
inline constexpr float TREE_CANOPY_BASE = 2.5f; // height of the lowest leaves
inline constexpr float TREE_CANOPY_HALF = 2.0f;
inline constexpr float TREE_HEIGHT = 7.5f;

// ---- Car ----------------------------------------------------------------------
inline constexpr float CAR_HALF_WIDTH = 1.0f;
inline constexpr float CAR_HALF_LENGTH = 2.0f;
inline constexpr float CAR_RIDE_HEIGHT = 0.6f;
inline constexpr float CAR_WHEEL_RADIUS = 0.4f;

// Driving model. Values are per second; they reproduce the original
// per-frame tuning at 60 fps.
inline constexpr float CAR_ACCELERATION = 3.6f;      // units/s^2 (W or S held)
inline constexpr float CAR_DRAG = 0.30f;             // exponential decay rate, 1/s
inline constexpr float CAR_MAX_FORWARD_SPEED = 12.0f; // units/s
inline constexpr float CAR_MAX_REVERSE_SPEED = 6.0f;  // units/s
inline constexpr float CAR_STOP_SPEED = 0.01f;       // snap to rest below this
inline constexpr float CAR_TURN_RATE = 1.2f;         // rad/s at or above CAR_FULL_STEER_SPEED
inline constexpr float CAR_FULL_STEER_SPEED = 3.0f;  // units/s

// Longest simulation step; protects against huge jumps after a stall
// (window drag, breakpoint) that would tunnel the car through walls.
inline constexpr float MAX_FRAME_TIME = 0.05f;

// Slack added to separating-axis tests so touching is not a crash.
inline constexpr float COLLISION_EPSILON = 0.01f;
} // namespace cfg
