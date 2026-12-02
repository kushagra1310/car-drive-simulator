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

// Road UV convention shared by every road mesh:
//   U runs across the road, 0 at one edge and 1 at the other.
//   V is distance along the centre line measured in road widths, so the
//   texture and lane markings have the same scale on every road.
// For closed loops, V is stretched very slightly so the loop length is a
// whole number of `vPeriod` (the dash period) and markings meet at the seam.

// Flat annulus in the XZ plane (the inner circular track).
MeshData ringTrack(float innerRadius, float outerRadius, int segments, float vPeriod);

// Flat rounded-rectangle loop in the XZ plane. halfWidth/halfDepth are the
// outer edge's half extents.
MeshData roundedRectTrack(float halfWidth, float halfDepth, float roadWidth,
                          float cornerRadius, int cornerSegments, float vPeriod);

// Straight road along +X from startX to endX, centred on Z = 0.
MeshData straightRoad(float startX, float endX, float width);

// Square ground plane of half-size `halfSize` in the XZ plane; UVs are in world units.
MeshData groundPlane(float halfSize);

// Square from -1 to 1 in the XY plane, facing +Z; used for billboards.
MeshData quad();
} // namespace geometry
