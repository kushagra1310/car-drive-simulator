#version 330 core
// Camera-facing quad used to draw the halo around a light source.
layout (location = 0) in vec3 aPos; // quad corner, -1..1 in XY

uniform mat4 view;
uniform mat4 projection;
uniform vec3 center; // world-space position of the lamp
uniform float radius; // world-space radius of the halo
uniform float pull;   // how far to move the quad towards the camera

out vec2 Offset;      // position inside the halo, -1..1
out float ViewDist;   // distance from the camera, for fog

void main()
{
    vec4 c = view * vec4(center, 1.0);
    float dist = length(c.xyz);

    // The lamp sits flush with the car body, which would cut the halo in
    // half. Slide the quad towards the camera and shrink it to match, so it
    // covers the same part of the screen but is no longer behind the body.
    float scale = max(dist - pull, 0.5 * dist) / dist;
    c.xyz *= scale;

    Offset = aPos.xy;
    ViewDist = dist;
    gl_Position = projection * (c + vec4(aPos.xy * radius * scale, 0.0, 0.0));
}
