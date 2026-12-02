#pragma once

#include <glm/glm.hpp>

#include <array>

// Oriented rectangle on the ground (XZ) plane.
struct OrientedBox
{
    glm::vec2 center;
    glm::vec2 axisX; // unit vector of the box's local X
    glm::vec2 axisZ; // unit vector of the box's local Z
    float halfX;
    float halfZ;

    // Box whose local Z axis points along `forward` (need not be normalized).
    static OrientedBox fromForward(const glm::vec3 &center, const glm::vec3 &forward,
                                   float halfX, float halfZ);
    // Box aligned with the world axes.
    static OrientedBox axisAligned(const glm::vec3 &center, float halfX, float halfZ);

    std::array<glm::vec2, 4> corners() const;
};

// Separating-axis overlap test for two oriented rectangles.
bool overlaps(const OrientedBox &a, const OrientedBox &b, float epsilon);

// True if any corner of `box` lies outside the axis-aligned region.
bool leavesRegion(const OrientedBox &box, float minX, float maxX, float minZ, float maxZ);
