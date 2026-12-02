#version 330 core
out vec4 FragColor;

in vec3 FragPos;
in vec3 Normal;
in vec2 TexCoords;

uniform bool useTexture;
uniform sampler2D texture1;
uniform bool isRoad;
uniform vec4 ourColour;
uniform bool isBuilding;
uniform vec3 buildingScale;
uniform vec3 viewPos;
uniform float specularStrength;
uniform float shininess;
uniform vec3 emissionColor;
uniform bool useEmission;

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

#define NR_POINT_LIGHTS 13
uniform DirLight dirLight;
uniform PointLight pointLights[NR_POINT_LIGHTS];
uniform int numPointLights;
uniform SpotLight spotLights[2];
uniform vec3 fogColor;
uniform float fogNear;
uniform float fogFar;
uniform bool isNight;

vec3 CalcDirLight(DirLight light, vec3 normal, vec3 viewDir, vec3 baseColor) {
    vec3 lightDir = normalize(-light.direction);
    float diff = max(dot(normal, lightDir), 0.0);
    diff = min(diff, 0.6);
    vec3 halfwayDir = normalize(lightDir + viewDir);
    float spec = pow(max(dot(normal, halfwayDir), 0.0), shininess);
    vec3 ambient = light.ambient * baseColor;
    vec3 diffuse = light.diffuse * diff * baseColor;
    vec3 specular = light.specular * spec * vec3(1.0);
    return (ambient + diffuse + (specular * specularStrength));
}

vec3 CalcPointLight(PointLight light, vec3 normal, vec3 fragPos, vec3 viewDir, vec3 baseColor) {
    vec3 lightDir = normalize(light.position - fragPos);
    float diff = max(dot(normal, lightDir), 0.0);
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), shininess);
    float distance = length(light.position - fragPos);
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * (distance * distance));
    vec3 ambient = light.ambient * baseColor;
    vec3 diffuse = light.diffuse * diff * baseColor;
    vec3 specular = light.specular * spec * vec3(1.0);
    return (ambient + diffuse + (specular * specularStrength)) * attenuation;
}

vec3 CalcSpotLight(SpotLight light, vec3 normal, vec3 fragPos, vec3 viewDir, vec3 baseColor) {
    vec3 lightDir = normalize(light.position - fragPos);
    float diff = max(dot(normal, lightDir), 0.0);
    vec3 reflectDir = reflect(-lightDir, normal);
    float spec = pow(max(dot(viewDir, reflectDir), 0.0), shininess);
    float distance = length(light.position - fragPos);
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * (distance * distance));

    // spotlight intensity (soft edges)
    float theta = dot(lightDir, normalize(-light.direction));
    float epsilon = light.cutOff - light.outerCutOff;
    float intensity = clamp((theta - light.outerCutOff) / epsilon, 0.0, 1.0);

    vec3 ambient = light.ambient * baseColor;
    vec3 diffuse = light.diffuse * diff * baseColor;
    vec3 specular = light.specular * spec * vec3(1.0);
    return (ambient + (diffuse + specular * specularStrength) * intensity) * attenuation;
}

void main() {
    vec3 baseColor;
    if (useTexture) {
        vec2 tiledUV = TexCoords * vec2(buildingScale.x * 0.5, buildingScale.y * 0.5);
        baseColor = texture(texture1, tiledUV).rgb;
    } else {
        baseColor = ourColour.rgb;
    }

    if (isRoad) {
        float centerDist = abs(TexCoords.x - 0.5);
        bool isDash = fract(TexCoords.y * 8.0) > 0.5;
        if (centerDist < 0.02 && isDash) {
            baseColor = vec3(0.9, 0.9, 0.9);
        }
        float edgeFade = smoothstep(0.0, 0.04, TexCoords.x) * smoothstep(0.0, 0.04, 1.0 - TexCoords.x);
        if (TexCoords.x < 0.04 || TexCoords.x > 0.96) {
            baseColor = mix(vec3(0.9, 0.9, 0.9), baseColor, edgeFade > 0.5 ? 1.0 : 0.0);
        }
    }

    vec3 norm = normalize(Normal);
    vec3 viewDir = normalize(viewPos - FragPos);

    vec3 result = CalcDirLight(dirLight, norm, viewDir, baseColor);
    for (int i = 0; i < min(numPointLights, NR_POINT_LIGHTS); i++)
        result += CalcPointLight(pointLights[i], norm, FragPos, viewDir, baseColor);
    for (int i = 0; i < 2; i++)
        result += CalcSpotLight(spotLights[i], norm, FragPos, viewDir, baseColor);

    if (isBuilding) {
        if (abs(norm.y) < 0.5) {
            if (TexCoords.x > 0.05 && TexCoords.x < 0.95 && TexCoords.y > 0.05 && TexCoords.y < 0.95) {
                float widthScale = abs(norm.z) > 0.5 ? buildingScale.x : buildingScale.z;
                vec2 gridUV = TexCoords * vec2(widthScale * 0.65, buildingScale.y * 0.25);
                vec2 grid = fract(gridUV);

                if (grid.x > 0.3 && grid.x < 0.7 && grid.y > 0.3 && grid.y < 0.7) {
                    float cellID = dot(floor(gridUV), vec2(12.9898, 78.233));
                    float rand = fract(sin(cellID + floor(FragPos.x + FragPos.z)) * 43758.5453);

                    if (abs(grid.x - 0.5) < 0.04 || abs(grid.y - 0.5) < 0.04) {
                        result = vec3(0.05, 0.05, 0.05); // window frame
                    } else if (isNight) {
                        result = (rand > 0.5) ? vec3(1.0, 0.85, 0.5)    // warm interior light
                                              : vec3(0.03, 0.04, 0.06); // dark night glass
                    } else {
                        result = (rand > 0.7) ? vec3(0.15, 0.15, 0.15)  // dark room / blinds
                                              : vec3(0.3, 0.5, 0.75);   // sky reflection
                    }
                }
            }
        }
    }

    float distance = length(viewPos - FragPos);
    float fogFactor = clamp((fogFar - distance) / (fogFar - fogNear), 0.0, 1.0);

    vec3 finalColor = result;
    if (useEmission)
        finalColor += emissionColor;

    FragColor = mix(vec4(fogColor, 1.0), vec4(finalColor, 1.0), fogFactor);
}
