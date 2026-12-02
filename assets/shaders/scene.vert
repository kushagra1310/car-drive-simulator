#version 330 core
layout (location = 0) in vec3 aPos;
layout (location = 1) in vec3 aNormal;
layout (location = 2) in vec2 aTex;

uniform mat4 model;
uniform mat3 normalMatrix; // transpose(inverse(mat3(model))), computed on the CPU
uniform mat4 view;
uniform mat4 projection;

out vec3 FragPos;
out vec3 Normal;
out vec3 LocalNormal; // object-space normal, used to identify box faces
out vec2 TexCoords;

void main()
{
    vec4 world = model * vec4(aPos, 1.0);
    FragPos = world.xyz;
    Normal = normalMatrix * aNormal;
    LocalNormal = aNormal;
    TexCoords = aTex;
    gl_Position = projection * view * world;
}
