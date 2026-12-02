#version 330 core
// Additive halo: a bright core fading to a soft glow at the edge.
in vec2 Offset;
in float ViewDist;

uniform vec3 color; // already scaled by intensity
uniform float fogNear;
uniform float fogFar;

out vec4 FragColor;

void main()
{
    float r = length(Offset);
    if (r >= 1.0)
        discard;

    float edge = 1.0 - r;
    float glow = edge * edge * 0.6 + exp(-r * r * 40.0);

    // Fade out in fog the same way the scene does.
    float fog = clamp((fogFar - ViewDist) / (fogFar - fogNear), 0.0, 1.0);
    FragColor = vec4(color * glow * fog, 1.0);
}
