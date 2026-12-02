#pragma once

#include "render/Mesh.h"

// Procedural mesh generators. All produce Y-up geometry centred on the origin
// unless noted otherwise.
namespace geometry
{
// Axis-aligned box with per-face normals and 0..1 UVs on every face.
MeshData cuboid(float width, float height, float depth);

// Capped cylinder whose axis runs along Z.
MeshData cylinder(float radius, float width, int sectors);

// Flat annulus in the XZ plane (the inner circular track).
// U runs 0 (inner edge) -> 1 (outer edge), V runs along the track.
MeshData ringTrack(float innerRadius, float outerRadius, int segments);

// Flat rounded-rectangle loop in the XZ plane. halfWidth/halfDepth are the
// outer edge's half extents. U/V as for ringTrack.
MeshData roundedRectTrack(float halfWidth, float halfDepth, float roadWidth,
                          float cornerRadius, int cornerSegments);

// Straight road along +X from startX to endX, centred on Z = 0.
MeshData straightRoad(float startX, float endX, float width);

// Square ground plane of half-size `halfSize` in the XZ plane; UVs are in world units.
MeshData groundPlane(float halfSize);
} // namespace geometry
