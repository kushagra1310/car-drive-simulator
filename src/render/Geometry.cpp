#include "render/Geometry.h"

#include <glm/gtc/constants.hpp>

#include <algorithm>
#include <cmath>

namespace geometry
{
namespace
{
constexpr float PI = glm::pi<float>();
constexpr glm::vec3 UP(0.0f, 1.0f, 0.0f);

// Appends a quad strip's indices for `count` consecutive (outer, inner) vertex pairs.
void appendStripIndices(std::vector<unsigned int> &indices, unsigned int base, int count)
{
    for (int i = 0; i < count - 1; ++i)
    {
        unsigned int k = base + i * 2;
        unsigned int next = k + 2;
        indices.insert(indices.end(), {k, next, k + 1, next, next + 1, k + 1});
    }
}
// Factor applied to V so a loop of `lengthInWidths` holds whole periods.
float loopVScale(float lengthInWidths, float period)
{
    float periods = std::max(1.0f, std::round(lengthInWidths / period));
    return periods * period / lengthInWidths;
}
} // namespace

MeshData cuboid(float width, float height, float depth)
{
    const float w = width / 2.0f;
    const float h = height / 2.0f;
    const float d = depth / 2.0f;

    MeshData m;
    m.vertices = {
        // Front (+Z)
        {{-w, -h, d}, {0, 0, 1}, {0, 0}},
        {{w, -h, d}, {0, 0, 1}, {1, 0}},
        {{w, h, d}, {0, 0, 1}, {1, 1}},
        {{-w, h, d}, {0, 0, 1}, {0, 1}},
        // Back (-Z)
        {{-w, -h, -d}, {0, 0, -1}, {1, 0}},
        {{-w, h, -d}, {0, 0, -1}, {1, 1}},
        {{w, h, -d}, {0, 0, -1}, {0, 1}},
        {{w, -h, -d}, {0, 0, -1}, {0, 0}},
        // Left (-X)
        {{-w, -h, -d}, {-1, 0, 0}, {0, 0}},
        {{-w, -h, d}, {-1, 0, 0}, {1, 0}},
        {{-w, h, d}, {-1, 0, 0}, {1, 1}},
        {{-w, h, -d}, {-1, 0, 0}, {0, 1}},
        // Right (+X)
        {{w, -h, -d}, {1, 0, 0}, {1, 0}},
        {{w, h, -d}, {1, 0, 0}, {1, 1}},
        {{w, h, d}, {1, 0, 0}, {0, 1}},
        {{w, -h, d}, {1, 0, 0}, {0, 0}},
        // Top (+Y)
        {{-w, h, -d}, {0, 1, 0}, {0, 1}},
        {{-w, h, d}, {0, 1, 0}, {0, 0}},
        {{w, h, d}, {0, 1, 0}, {1, 0}},
        {{w, h, -d}, {0, 1, 0}, {1, 1}},
        // Bottom (-Y)
        {{-w, -h, -d}, {0, -1, 0}, {0, 0}},
        {{w, -h, -d}, {0, -1, 0}, {1, 0}},
        {{w, -h, d}, {0, -1, 0}, {1, 1}},
        {{-w, -h, d}, {0, -1, 0}, {0, 1}},
    };
    for (unsigned int face = 0; face < 6; ++face)
    {
        unsigned int b = face * 4;
        m.indices.insert(m.indices.end(), {b, b + 1, b + 2, b, b + 2, b + 3});
    }
    return m;
}

MeshData cylinder(float radius, float width, int sectors)
{
    MeshData m;
    const float hw = width / 2.0f;
    const float step = 2.0f * PI / sectors;

    // Curved side
    for (int i = 0; i <= sectors; ++i)
    {
        float a = i * step;
        float x = radius * std::cos(a);
        float y = radius * std::sin(a);
        glm::vec3 n = glm::normalize(glm::vec3(x, y, 0.0f));
        float u = (float)i / sectors;
        m.vertices.push_back({{x, y, hw}, n, {u, 1.0f}});
        m.vertices.push_back({{x, y, -hw}, n, {u, 0.0f}});
    }
    for (int i = 0; i < sectors; ++i)
    {
        unsigned int k1 = i * 2, k2 = k1 + 1, k3 = k1 + 2, k4 = k1 + 3;
        m.indices.insert(m.indices.end(), {k1, k2, k3, k2, k4, k3});
    }

    // Caps: triangle fans; the -Z cap reverses winding.
    for (float side : {1.0f, -1.0f})
    {
        unsigned int center = m.vertices.size();
        glm::vec3 n(0.0f, 0.0f, side);
        m.vertices.push_back({{0.0f, 0.0f, side * hw}, n, {0.5f, 0.5f}});
        for (int i = 0; i <= sectors; ++i)
        {
            float a = i * step;
            float c = std::cos(a), s = std::sin(a);
            m.vertices.push_back({{radius * c, radius * s, side * hw}, n, {c * 0.5f + 0.5f, s * 0.5f + 0.5f}});
        }
        for (int i = 0; i < sectors; ++i)
        {
            unsigned int a = center + i + 1, b = center + i + 2;
            if (side > 0)
                m.indices.insert(m.indices.end(), {center, a, b});
            else
                m.indices.insert(m.indices.end(), {center, b, a});
        }
    }
    return m;
}

MeshData ringTrack(float innerRadius, float outerRadius, int segments, float vPeriod)
{
    MeshData m;
    const float step = 2.0f * PI / segments;
    const float width = outerRadius - innerRadius;
    const float centreRadius = (innerRadius + outerRadius) / 2.0f;
    const float loopV = 2.0f * PI * centreRadius / width;
    const float vScale = loopVScale(loopV, vPeriod);
    for (int i = 0; i <= segments; ++i)
    {
        float a = i * step;
        float c = std::cos(a), s = std::sin(a);
        float v = loopV * vScale * i / segments;
        m.vertices.push_back({{outerRadius * c, 0.0f, outerRadius * s}, UP, {1.0f, v}});
        m.vertices.push_back({{innerRadius * c, 0.0f, innerRadius * s}, UP, {0.0f, v}});
    }
    appendStripIndices(m.indices, 0, segments + 1);
    return m;
}

MeshData roundedRectTrack(float halfWidth, float halfDepth, float roadWidth,
                          float cornerRadius, int cornerSegments, float vPeriod)
{
    MeshData m;
    const float cx = halfWidth - cornerRadius;
    const float cz = halfDepth - cornerRadius;
    const float innerR = cornerRadius - roadWidth;
    const float outerR = cornerRadius;

    const glm::vec2 centers[4] = {{cx, cz}, {-cx, cz}, {-cx, -cz}, {cx, -cz}};
    const float startAngles[4] = {0.0f, PI / 2.0f, PI, 3.0f * PI / 2.0f};

    // Lengths along the centre line, converted to road widths.
    const float centreR = cornerRadius - roadWidth / 2.0f;
    const float loopV = (2.0f * (2.0f * cx + 2.0f * cz) + 2.0f * PI * centreR) / roadWidth;
    const float vScale = loopVScale(loopV, vPeriod) / roadWidth;
    const float arcStep = (PI / 2.0f) * centreR / cornerSegments * vScale;

    float v = 0.0f;
    int pairs = 0;
    for (int i = 0; i < 4; ++i)
    {
        for (int j = 0; j <= cornerSegments; ++j)
        {
            float a = startAngles[i] + (PI / 2.0f) * ((float)j / cornerSegments);
            float c = std::cos(a), s = std::sin(a);
            if (j > 0)
                v += arcStep;
            m.vertices.push_back({{centers[i].x + outerR * c, 0.0f, centers[i].y + outerR * s}, UP, {1.0f, v}});
            m.vertices.push_back({{centers[i].x + innerR * c, 0.0f, centers[i].y + innerR * s}, UP, {0.0f, v}});
            ++pairs;
        }
        v += ((i % 2 == 0) ? 2.0f * cx : 2.0f * cz) * vScale;
    }
    // Duplicate the first pair with the final V so the loop closes without a UV seam.
    m.vertices.push_back({{centers[0].x + outerR, 0.0f, centers[0].y}, UP, {1.0f, v}});
    m.vertices.push_back({{centers[0].x + innerR, 0.0f, centers[0].y}, UP, {0.0f, v}});
    ++pairs;

    appendStripIndices(m.indices, 0, pairs);
    return m;
}

MeshData straightRoad(float startX, float endX, float width)
{
    const float hz = width / 2.0f;
    const float len = endX - startX;
    const float y = 0.005f; // lifted slightly to avoid z-fighting where it meets other roads
    MeshData m;
    m.vertices = {
        {{startX, y, -hz}, UP, {0.0f, 0.0f}},
        {{endX, y, -hz}, UP, {0.0f, len / width}},
        {{endX, y, hz}, UP, {1.0f, len / width}},
        {{startX, y, hz}, UP, {1.0f, 0.0f}},
    };
    m.indices = {0, 1, 2, 0, 2, 3};
    return m;
}

MeshData groundPlane(float s)
{
    MeshData m;
    m.vertices = {
        {{-s, 0.0f, -s}, UP, {0.0f, 0.0f}},
        {{s, 0.0f, -s}, UP, {s, 0.0f}},
        {{s, 0.0f, s}, UP, {s, s}},
        {{-s, 0.0f, s}, UP, {0.0f, s}},
    };
    m.indices = {0, 1, 2, 0, 2, 3};
    return m;
}

MeshData quad()
{
    const glm::vec3 normal(0.0f, 0.0f, 1.0f);
    MeshData m;
    m.vertices = {
        {{-1.0f, -1.0f, 0.0f}, normal, {0.0f, 0.0f}},
        {{1.0f, -1.0f, 0.0f}, normal, {1.0f, 0.0f}},
        {{1.0f, 1.0f, 0.0f}, normal, {1.0f, 1.0f}},
        {{-1.0f, 1.0f, 0.0f}, normal, {0.0f, 1.0f}},
    };
    m.indices = {0, 1, 2, 0, 2, 3};
    return m;
}
} // namespace geometry
