#version 330 core
out vec4 FragColor;

in vec3 FragPos;
in vec3 Normal;
in vec3 LocalNormal;
in vec2 TexCoords;

// ---- Material -------------------------------------------------------------------
uniform vec4 ourColour;
uniform bool useTexture;
uniform sampler2D texture1;
uniform vec2 uvScale; // texture repeats per UV unit (non-building surfaces)
uniform float specularStrength;
uniform float shininess;
uniform bool useEmission;
uniform vec3 emissionColor;

// ---- Surface kinds ----------------------------------------------------------------
uniform bool isRoad;
uniform float dashPeriod; // centre-line dash period, in road V units

uniform bool isBuilding;
uniform vec3 buildingScale; // full extents of the building box
uniform float buildingSeed; // varies the lit-window pattern per building

// ---- Scene --------------------------------------------------------------------------
uniform vec3 viewPos;
uniform bool isNight;
uniform vec3 fogColor;
uniform float fogNear;
uniform float fogFar;

struct DirLight {
    vec3 direction;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

struct PointLight {
    vec3 position;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    float constant;
    float linear;
    float quadratic;
};

struct SpotLight {
    vec3 position;
    vec3 direction;
    float cutOff;
    float outerCutOff;
    float constant;
    float linear;
    float quadratic;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
};

// Must match cfg::MAX_POINT_LIGHTS in src/game/Config.h.
#define NR_POINT_LIGHTS 13
#define NR_SPOT_LIGHTS 2
uniform DirLight dirLight;
uniform PointLight pointLights[NR_POINT_LIGHTS];
uniform int numPointLights;
uniform SpotLight spotLights[NR_SPOT_LIGHTS];

const vec3 MARKING_WHITE = vec3(0.9);

// Blinn-Phong specular term, shared by every light type.
float specularTerm(vec3 normal, vec3 lightDir, vec3 viewDir) {
    vec3 halfwayDir = normalize(lightDir + viewDir);
    return pow(max(dot(normal, halfwayDir), 0.0), shininess);
}

float attenuation(float constant, float linear, float quadratic, float d) {
    return 1.0 / (constant + linear * d + quadratic * d * d);
}

vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewDir, vec3 baseColor) {
    vec3 lightDir = normalize(-light.direction);
    // Diffuse is capped so the sun never washes surfaces out completely.
    float diff = min(max(dot(normal, lightDir), 0.0), 0.6);
    float spec = specularTerm(normal, lightDir, viewDir);
    return light.ambient * baseColor
         + light.diffuse * diff * baseColor
         + light.specular * spec * specularStrength;
}

vec3 CalcPointLight(PointLight light, vec3 normal, vec3 viewDir, vec3 baseColor) {
    vec3 toLight = light.position - FragPos;
    vec3 lightDir = normalize(toLight);
    float diff = max(dot(normal, lightDir), 0.0);
    float spec = specularTerm(normal, lightDir, viewDir);
    float att = attenuation(light.constant, light.linear, light.quadratic, length(toLight));
    return (light.ambient * baseColor
          + light.diffuse * diff * baseColor
          + light.specular * spec * specularStrength) * att;
}

vec3 CalcSpotLight(SpotLight light, vec3 normal, vec3 viewDir, vec3 baseColor) {
    vec3 toLight = light.position - FragPos;
    vec3 lightDir = normalize(toLight);
    float diff = max(dot(normal, lightDir), 0.0);
    float spec = specularTerm(normal, lightDir, viewDir);
    float att = attenuation(light.constant, light.linear, light.quadratic, length(toLight));

    // Soft cone edge between cutOff and outerCutOff (both cosines).
    float theta = dot(lightDir, normalize(-light.direction));
    float cone = clamp((theta - light.outerCutOff) / (light.cutOff - light.outerCutOff), 0.0, 1.0);

    return (light.ambient * baseColor
          + (light.diffuse * diff * baseColor + light.specular * spec * specularStrength) * cone) * att;
}

// Width/height of the box face this fragment is on, from the object-space normal.
vec2 buildingFaceSize() {
    vec3 n = abs(LocalNormal);
    if (n.y > 0.5) return buildingScale.xz;
    if (n.z > 0.5) return buildingScale.xy;
    return buildingScale.zy;
}

float hash(vec2 p) {
    return fract(sin(dot(p, vec2(12.9898, 78.233))) * 43758.5453);
}

vec3 roadMarkings(vec3 baseColor) {
    // U runs across the road (0..1), V along it.
    bool centreDash = abs(TexCoords.x - 0.5) < 0.02 && fract(TexCoords.y / dashPeriod) > 0.5;
    bool edgeLine = TexCoords.x < 0.02 || TexCoords.x > 0.98;
    return (centreDash || edgeLine) ? MARKING_WHITE : baseColor;
}

// Returns true and sets `color` if the fragment is part of a window.
bool buildingWindow(out vec3 color) {
    color = vec3(0.0);
    if (abs(LocalNormal.y) > 0.5)
        return false; // roof / floor
    if (any(lessThan(TexCoords, vec2(0.05))) || any(greaterThan(TexCoords, vec2(0.95))))
        return false; // keep a margin around each wall

    vec2 face = buildingFaceSize();
    vec2 gridUV = TexCoords * vec2(face.x * 0.65, face.y * 0.25);
    vec2 cell = fract(gridUV);
    if (any(lessThan(cell, vec2(0.3))) || any(greaterThan(cell, vec2(0.7))))
        return false; // wall between windows

    if (abs(cell.x - 0.5) < 0.04 || abs(cell.y - 0.5) < 0.04) {
        color = vec3(0.05); // window frame cross
        return true;
    }

    // One random value per window: depends only on the cell, the face and the building.
    float faceId = dot(LocalNormal, vec3(1.0, 3.0, 5.0));
    float r = hash(floor(gridUV) + vec2(faceId * 17.0, buildingSeed * 31.0));
    if (isNight)
        color = (r > 0.5) ? vec3(1.0, 0.85, 0.5)    // warm interior light
                          : vec3(0.03, 0.04, 0.06); // dark glass
    else
        color = (r > 0.7) ? vec3(0.15)              // dark room / blinds
                          : vec3(0.3, 0.5, 0.75);   // sky reflection
    return true;
}

void main() {
    vec3 baseColor = ourColour.rgb;
    if (useTexture) {
        vec2 tiling = isBuilding ? buildingFaceSize() * 0.5 : uvScale;
        baseColor = texture(texture1, TexCoords * tiling).rgb;
    }
    if (isRoad)
        baseColor = roadMarkings(baseColor);

    vec3 norm = normalize(Normal);
    vec3 viewDir = normalize(viewPos - FragPos);

    vec3 result = CalcDirLight(dirLight, norm, viewDir, baseColor);
    for (int i = 0; i < min(numPointLights, NR_POINT_LIGHTS); i++)
        result += CalcPointLight(pointLights[i], norm, viewDir, baseColor);
    for (int i = 0; i < NR_SPOT_LIGHTS; i++)
        result += CalcSpotLight(spotLights[i], norm, viewDir, baseColor);

    vec3 windowColor;
    if (isBuilding && buildingWindow(windowColor))
        result = windowColor; // windows are self-lit / reflective, not shaded

    if (useEmission)
        result += emissionColor;

    float fogFactor = clamp((fogFar - length(viewPos - FragPos)) / (fogFar - fogNear), 0.0, 1.0);
    FragColor = vec4(mix(fogColor, result, fogFactor), 1.0);
}
