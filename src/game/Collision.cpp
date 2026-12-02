#include "game/Collision.h"

#include <cmath>

OrientedBox OrientedBox::fromForward(const glm::vec3 &center, const glm::vec3 &forward,
                                     float halfX, float halfZ)
{
    glm::vec2 z = glm::normalize(glm::vec2(forward.x, forward.z));
    glm::vec2 x(z.y, -z.x); // perpendicular in the ground plane
    return {glm::vec2(center.x, center.z), x, z, halfX, halfZ};
}

OrientedBox OrientedBox::axisAligned(const glm::vec3 &center, float halfX, float halfZ)
{
    return {glm::vec2(center.x, center.z), {1.0f, 0.0f}, {0.0f, 1.0f}, halfX, halfZ};
}

std::array<glm::vec2, 4> OrientedBox::corners() const
{
    glm::vec2 ex = axisX * halfX;
    glm::vec2 ez = axisZ * halfZ;
    return {center + ex + ez, center - ex + ez, center + ex - ez, center - ex - ez};
}

namespace
{
float projectedRadius(const OrientedBox &b, const glm::vec2 &axis)
{
    return b.halfX * std::abs(glm::dot(b.axisX, axis)) + b.halfZ * std::abs(glm::dot(b.axisZ, axis));
}
} // namespace

bool overlaps(const OrientedBox &a, const OrientedBox &b, float epsilon)
{
    const glm::vec2 d = b.center - a.center;
    const glm::vec2 axes[4] = {a.axisX, a.axisZ, b.axisX, b.axisZ};
    for (const glm::vec2 &axis : axes)
    {
        float dist = std::abs(glm::dot(d, axis));
        if (dist > projectedRadius(a, axis) + projectedRadius(b, axis) + epsilon)
            return false; // found a separating axis
    }
    return true;
}

bool leavesRegion(const OrientedBox &box, float minX, float maxX, float minZ, float maxZ)
{
    for (const glm::vec2 &c : box.corners())
        if (c.x < minX || c.x > maxX || c.y < minZ || c.y > maxZ)
            return true;
    return false;
}
