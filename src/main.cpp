#include "render/Geometry.h"
#include "render/Mesh.h"
#include "render/Shader.h"
#include "render/Texture.h"

#include <glad/glad.h>
#include <GLFW/glfw3.h>
#include <glm/glm.hpp>
#include <glm/gtc/matrix_transform.hpp>

#include "imgui.h"
#include "imgui_impl_glfw.h"
#include "imgui_impl_opengl3.h"

#include <algorithm>
#include <cmath>
#include <ctime>
#include <iostream>
#include <string>
#include <vector>

using namespace std;

const unsigned int SCR_WIDTH = 800;
const unsigned int SCR_HEIGHT = 800;


struct Building
{
    glm::vec3 position;
    glm::vec3 scale;
    glm::vec3 color;
    glm::vec3 lightColor;
    int type;
    float fanSpeed;
    float lightPhase;
};

struct StreetLight
{
    glm::vec3 position;
    glm::vec3 direction;
};

enum camera_mode
{
    SKY_CAM,
    CAR_CAM,
    GROUND_CAM,
    LIGHT_CAM,
    HELI_CAM,
    CINEMATIC_CAM,

};
bool brakePressed;


float camx = 0.0f, camy = 40.0f, camz = 10.0f;
float trackinnerRadius = 6.0f;
float trackouterRadius = 10.0f;
float trackRadius = (trackinnerRadius + trackouterRadius) / 2.0f;
float fanAngle = 0.0f;
float fanSpeed = 0.01f;

float worldMinX = -25.0f;
float worldMaxX = 25.0f;
float worldMinZ = -25.0f;
float worldMaxZ = 25.0f;
float wallHeight = 5.0f;
float wallThickness = 1.0f;

float carHalfX = 1.0f;
float carHalfZ = 2.0f;

float epsilon = 0.01f;
float camYaw = 0.0f;
float heliYaw = 0.0f;
int cur_camera_mode = 5;
bool gameOver = false;
bool isNightMode = false;
bool headlightsOn = false;

int buildingcamchosen = 0;
const int numBuildings = 5;

vector<glm::vec3> lightColors = {
    {1.0f, 0.8f, 0.6f}, // warm
    {0.6f, 0.8f, 1.0f}, // cool
    {1.0f, 1.0f, 0.7f}  // soft white
};



class Car
{
public:
    float trackRadius;
    glm::vec3 position;
    float rotationAngle;
    float speed;
    float wheelRotation;
    float angle;
    glm::vec3 bodySize;
    glm::vec3 cabinSize;
    float wheelScale;
    glm::vec3 direction;

    Car(float radius) : trackRadius(radius), position(glm::vec3(trackRadius, 0.6f, 0.0f)), rotationAngle(0.0f), speed(0.0f), wheelRotation(0.0f), angle(0.0f),
                        bodySize(2.0f, 0.5f, 4.0f),
                        cabinSize(1.5f, 0.6f, 2.0f),
                        wheelScale(1.0f),
                        direction(glm::vec3(0.0f, 0.0f, 1.0f)) {}

    void draw(Shader &shader, Mesh &cubeMesh, Mesh &wheelMesh)
    {
        glm::vec3 trueForward = glm::normalize(-direction);
        glm::vec3 trueRight = glm::normalize(glm::cross(trueForward, glm::vec3(0, 1, 0)));
        glm::vec3 up = glm::vec3(0, 1, 0);

        glm::vec3 leftHoloPos = position + trueForward * 1.95f + trueRight * 0.7f + up * 0.1f;
        glm::vec3 rightHoloPos = position + trueForward * 1.95f - trueRight * 0.7f + up * 0.1f;
        glm::vec3 headlightColor = glm::vec3(1.0f, 1.0f, 0.9f);
        shader.setVec3("spotLights[0].position", leftHoloPos);
        shader.setVec3("spotLights[0].direction", trueForward);
        shader.setVec3("spotLights[1].position", rightHoloPos);
        shader.setVec3("spotLights[1].direction", trueForward);
        shader.setFloat("spotLights[0].constant", 1.0f);
        shader.setFloat("spotLights[0].linear", 0.045f);
        shader.setFloat("spotLights[0].quadratic", 0.0075f);
        shader.setFloat("spotLights[0].cutOff", glm::cos(glm::radians(15.0f)));
        shader.setFloat("spotLights[0].outerCutOff", glm::cos(glm::radians(25.0f)));
        shader.setFloat("spotLights[1].constant", 1.0f);
        shader.setFloat("spotLights[1].linear", 0.045f);
        shader.setFloat("spotLights[1].quadratic", 0.0075f);
        shader.setFloat("spotLights[1].cutOff", glm::cos(glm::radians(15.0f)));
        shader.setFloat("spotLights[1].outerCutOff", glm::cos(glm::radians(25.0f)));
        shader.setVec3("spotLights[1].specular", 1.0f, 1.0f, 1.0f);
        shader.setVec3("spotLights[0].specular", 1.0f, 1.0f, 1.0f);
        if (headlightsOn)
        {
            shader.setVec3("spotLights[0].ambient", 0.0f, 0.0f, 0.0f);
            shader.setVec3("spotLights[0].diffuse", headlightColor * 2.0f);
            shader.setVec3("spotLights[1].ambient", 0.0f, 0.0f, 0.0f);
            shader.setVec3("spotLights[1].diffuse", headlightColor * 2.0f);
        }
        else
        {
            shader.setVec3("spotLights[0].diffuse", 0.0f, 0.0f, 0.0f);
            shader.setVec3("spotLights[0].ambient", 0.0f, 0.0f, 0.0f);
            shader.setVec3("spotLights[1].diffuse", 0.0f, 0.0f, 0.0f);
            shader.setVec3("spotLights[1].ambient", 0.0f, 0.0f, 0.0f);
        }

        glm::mat4 model = glm::mat4(1.0f);
        model = glm::translate(model, position);
        model = glm::rotate(model, glm::radians(rotationAngle), glm::vec3(0, 1, 0));

        shader.setVec4("ourColour", 0.6f, 0.05f, 0.05f, 1.0f);
        shader.setFloat("specularStrength", 1.5f);
        shader.setFloat("shininess", 64.0f);
        glm::mat4 bodyBase = glm::scale(model, glm::vec3(2.0f, 0.5f, 4.0f));
        shader.setMat4("model", bodyBase);
        cubeMesh.draw();

        shader.setVec4("ourColour", 0.05f, 0.05f, 0.05f, 1.0f);
        shader.setFloat("specularStrength", 2.0f);
        shader.setFloat("shininess", 128.0f);
        glm::mat4 cabin = glm::translate(model, glm::vec3(0.0f, 0.5f, -0.2f));
        cabin = glm::scale(cabin, glm::vec3(1.6f, 0.45f, 2.0f));
        shader.setMat4("model", cabin);
        cubeMesh.draw();

        shader.setFloat("specularStrength", 2.0f);
        shader.setBool("useEmission", true);

        if (headlightsOn)
        {
            shader.setVec3("emissionColor", 1.5f, 1.5f, 1.2f);
            shader.setFloat("specularStrength", 0.0f);
        }
        else
        {
            shader.setVec3("emissionColor", 0.0f, 0.0f, 0.0f);
        }

        glm::mat4 hlLeft = glm::translate(model, glm::vec3(0.7f, 0.1f, 1.95f));
        hlLeft = glm::scale(hlLeft, glm::vec3(0.4f, 0.15f, 0.11f));
        shader.setMat4("model", hlLeft);
        cubeMesh.draw();

        glm::mat4 hlRight = glm::translate(model, glm::vec3(-0.7f, 0.1f, 1.95f));
        hlRight = glm::scale(hlRight, glm::vec3(0.4f, 0.15f, 0.11f));
        shader.setMat4("model", hlRight);
        cubeMesh.draw();

        if (brakePressed)
        {
            shader.setVec3("emissionColor", 2.5f, 0.0f, 0.0f);
        }
        else
        {
            shader.setVec3("emissionColor", 0.6f, 0.0f, 0.0f);
        }
        shader.setFloat("specularStrength", 0.0f);

        shader.setVec4("ourColour", 1.0f, 0.1f, 0.1f, 1.0f);

        glm::mat4 tlLeft = glm::translate(model, glm::vec3(0.7f, 0.1f, -1.95f));
        tlLeft = glm::scale(tlLeft, glm::vec3(0.4f, 0.15f, 0.11f));
        shader.setMat4("model", tlLeft);
        cubeMesh.draw();

        glm::mat4 tlRight = glm::translate(model, glm::vec3(-0.7f, 0.1f, -1.95f));
        tlRight = glm::scale(tlRight, glm::vec3(0.4f, 0.15f, 0.11f));
        shader.setMat4("model", tlRight);
        cubeMesh.draw();
        shader.setBool("useEmission", false);

        shader.setVec4("ourColour", 0.1f, 0.1f, 0.1f, 1.0f);
        glm::mat4 strut1 = glm::translate(model, glm::vec3(0.6f, 0.4f, -1.7f));
        strut1 = glm::scale(strut1, glm::vec3(0.05f, 0.3f, 0.1f));
        shader.setMat4("model", strut1);
        cubeMesh.draw();

        glm::mat4 strut2 = glm::translate(model, glm::vec3(-0.6f, 0.4f, -1.7f));
        strut2 = glm::scale(strut2, glm::vec3(0.05f, 0.3f, 0.1f));
        shader.setMat4("model", strut2);
        cubeMesh.draw();

        shader.setVec4("ourColour", 0.6f, 0.05f, 0.05f, 1.0f);
        glm::mat4 wing = glm::translate(model, glm::vec3(0.0f, 0.55f, -1.8f));
        wing = glm::scale(wing, glm::vec3(1.8f, 0.05f, 0.3f));
        shader.setMat4("model", wing);
        cubeMesh.draw();

        drawWheel(shader, wheelMesh, model, glm::vec3(0.85f, -0.2f, 1.2f));
        drawWheel(shader, wheelMesh, model, glm::vec3(-0.85f, -0.2f, 1.2f));
        drawWheel(shader, wheelMesh, model, glm::vec3(0.85f, -0.2f, -1.2f));
        drawWheel(shader, wheelMesh, model, glm::vec3(-0.85f, -0.2f, -1.2f));
    }

    void update()
    {
        speed *= 0.995f;
        position += direction * speed;

        // float dist = sqrt(position.x * position.x + position.z * position.z);

        // float error = dist - trackRadius;

        // float correction = 0.1f;

        // if (dist > 0.0f)
        // {
        //     position.x -= correction * error * (position.x / dist);
        //     position.z -= correction * error * (position.z / dist);
        // }

        position.y = 0.6f;
        rotationAngle = glm::degrees(atan2(-direction.x, -direction.z));

        // wheel rotation
        wheelRotation -= speed * 50.0f;
    }

private:
    void drawWheel(Shader &s, Mesh &m, glm::mat4 parentModel, glm::vec3 offset)
    {
        s.setVec4("ourColour", 0.05f, 0.05f, 0.05f, 1.0f);
        s.setFloat("specularStrength", 0.1f);
        s.setFloat("shininess", 4.0f);

        glm::mat4 wheelModel = glm::translate(parentModel, offset);
        wheelModel = glm::rotate(wheelModel, glm::radians(wheelRotation), glm::vec3(1.0f, 0.0f, 0.0f));
        wheelModel = glm::rotate(wheelModel, glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f));
        wheelModel = glm::scale(wheelModel, glm::vec3(0.8f, 0.8f, 0.8f) * wheelScale);
        s.setMat4("model", wheelModel);
        m.draw();

        s.setVec4("ourColour", 0.7f, 0.7f, 0.7f, 1.0f);
        s.setFloat("specularStrength", 2.0f);
        s.setFloat("shininess", 64.0f);

        glm::mat4 rimModel = glm::translate(parentModel, offset);

        float rimOffset = (offset.x > 0) ? 0.01f : -0.01f;
        rimModel = glm::translate(rimModel, glm::vec3(rimOffset, 0.0f, 0.0f));

        rimModel = glm::rotate(rimModel, glm::radians(wheelRotation), glm::vec3(1.0f, 0.0f, 0.0f));
        rimModel = glm::rotate(rimModel, glm::radians(90.0f), glm::vec3(0.0f, 1.0f, 0.0f));

        rimModel = glm::scale(rimModel, glm::vec3(0.4f, 0.82f, 0.4f) * wheelScale);
        s.setMat4("model", rimModel);
        m.draw();
    }
};

void framebuffer_size_callback(GLFWwindow *window, int width, int height);


void processInput(GLFWwindow *window, Car &car);


bool checkWallCollision(Car &car);

bool checkBuildingCollision(Car &car, vector<Building> &buildings);

bool checkTreeCollision(Car &car);

bool checkStreetLightCollision(Car &car, vector<StreetLight> &perimeterLights);

void drawTree(Shader &shader, Mesh &cubeMesh, Mesh &wheelMesh, glm::vec3 position, unsigned int barkTex, unsigned int leavesTex);


int main()
{
    srand(time(0));
    glfwInit();
    glfwWindowHint(GLFW_CONTEXT_VERSION_MAJOR, 3);
    glfwWindowHint(GLFW_CONTEXT_VERSION_MINOR, 3);
    glfwWindowHint(GLFW_OPENGL_PROFILE, GLFW_OPENGL_CORE_PROFILE);

    glfwWindowHint(GLFW_SAMPLES, 4);
    GLFWwindow *window = glfwCreateWindow(SCR_WIDTH, SCR_HEIGHT, "LearnOpenGL", NULL, NULL);
    if (window == NULL)
    {
        cout << "Failed to create GLFW window" << "\n";
        glfwTerminate();
        return -1;
    }

    glfwMakeContextCurrent(window);
    glfwSwapInterval(1);
    glfwSetFramebufferSizeCallback(window, framebuffer_size_callback);

    if (!gladLoadGLLoader((GLADloadproc)glfwGetProcAddress))
    {
        cout << "Failed to initialize GLAD" << "\n";
        return -1;
    }
    glEnable(GL_MULTISAMPLE);

    unsigned int brickTex = loadTexture("assets/textures/brick.jpg");
    unsigned int woodTex = loadTexture("assets/textures/wood.jpg");
    unsigned int glassTex = loadTexture("assets/textures/glass.jpg");
    unsigned int grassTex = loadTexture("assets/textures/grass.jpg");
    unsigned int asphaltTex = loadTexture("assets/textures/asphalt.jpg");
    unsigned int leavesTex = loadTexture("assets/textures/leaves.jpg");
    unsigned int barkTex = loadTexture("assets/textures/bark.jpg");

    // IMGUI INITIALIZATION
    IMGUI_CHECKVERSION();
    ImGui::CreateContext();
    ImGuiIO &io = ImGui::GetIO();
    (void)io;
    ImGui::StyleColorsDark();
    ImGui_ImplGlfw_InitForOpenGL(window, true);
    ImGui_ImplOpenGL3_Init("#version 330 core");

    glEnable(GL_DEPTH_TEST);
    glViewport(0, 0, SCR_WIDTH, SCR_HEIGHT);

    Shader shader("assets/shaders/scene.vert", "assets/shaders/scene.frag");
    Car car(trackRadius);

    Mesh cubeMesh(geometry::cuboid(1.0f, 1.0f, 1.0f));
    Mesh wheelMesh(geometry::cylinder(0.5f, 0.3f, 20));

    float outerRoadMargin = 2.0f;
    float outerRoadWidth = 4.0f;
    float outerCornerRadius = 6.0f;

    float outerHw = worldMaxX - outerRoadMargin;
    float outerHd = worldMaxZ - outerRoadMargin;

    float outerInnerBound = outerHw - outerRoadWidth;

    Mesh outerTrackMesh(geometry::roundedRectTrack(outerHw, outerHd, outerRoadWidth, outerCornerRadius, 20));
    Mesh laneMesh(geometry::straightRoad(trackouterRadius, outerInnerBound, outerRoadWidth));

    float lightOffsetZ = outerHd + 0.5f;
    float lightOffsetX = outerHw + 0.5f;

    float spreadX = outerHw / 2.0f;
    float spreadZ = outerHd / 2.0f;

    vector<StreetLight> perimeterLights = {
        // Top edge (facing -Z)
        {{spreadX, 0.0f, lightOffsetZ}, {0.0f, 0.0f, -1.0f}},
        {{-spreadX, 0.0f, lightOffsetZ}, {0.0f, 0.0f, -1.0f}},
        // Bottom edge (facing +Z)
        {{spreadX, 0.0f, -lightOffsetZ}, {0.0f, 0.0f, 1.0f}},
        {{-spreadX, 0.0f, -lightOffsetZ}, {0.0f, 0.0f, 1.0f}},
        // Right edge (facing -X)
        {{lightOffsetX, 0.0f, spreadZ}, {-1.0f, 0.0f, 0.0f}},
        {{lightOffsetX, 0.0f, -spreadZ}, {-1.0f, 0.0f, 0.0f}},
        // Left edge (facing +X)
        {{-lightOffsetX, 0.0f, spreadZ}, {1.0f, 0.0f, 0.0f}},
        {{-lightOffsetX, 0.0f, -spreadZ}, {1.0f, 0.0f, 0.0f}}};

    Mesh trackMesh(geometry::ringTrack(trackinnerRadius, trackouterRadius, 100));
    Mesh worldMesh(geometry::groundPlane(300.0f));

    vector<Building> buildings;

    float radius = trackouterRadius + 3.0f;

    float forbiddenAngle = 0.0f;     // lane direction (+X)
    float gap = glm::radians(40.0f); // size of empty region

    float uniformDistanceToTrack = 0.3f;

    float usableAngle = 2 * M_PI - gap;

    float arcPerBuilding = usableAngle / numBuildings;

    for (int i = 0; i < numBuildings; i++)
    {
        float angle = (gap / 2.0f) + (i * arcPerBuilding) + (arcPerBuilding / 2.0f);

        Building b;

        int floors = 1 + rand() % 3;
        float height = floors * 4.0f;

        float bWidth = 4.0f + (rand() % 3);
        float bDepth = 4.0f + (rand() % 3);

        b.scale = glm::vec3(bWidth, height, bDepth);
        float specificRadius = trackouterRadius + uniformDistanceToTrack + (b.scale.z / 2.0f);
        b.position = glm::vec3(
            specificRadius * cos(angle),
            b.scale.y / 2.0f,
            specificRadius * sin(angle));

        b.type = rand() % 3;

        b.color = glm::vec3(
            (rand() % 100) / 100.0f,
            (rand() % 100) / 100.0f,
            (rand() % 100) / 100.0f);

        b.lightColor = lightColors[rand() % lightColors.size()];
        b.fanSpeed = 0.01f + (rand() % 100) / 10000.0f;
        b.lightPhase = rand() % 360;

        buildings.push_back(b);
    }

    while (!glfwWindowShouldClose(window))
    {
        ImGui_ImplOpenGL3_NewFrame();
        ImGui_ImplGlfw_NewFrame();
        ImGui::NewFrame();

        ImGui::Begin("Simulation Stats");
        ImGui::Text("Car Speed: %f", -car.speed);
        ImGui::Text("Day/Night: %s", (isNightMode)?"Night":"Day");
        ImGui::Text("Headlights: %s", (headlightsOn)?"On":"Off");
        ImGui::End();
        if (isNightMode)
            glClearColor(0.02f, 0.02f, 0.08f, 1.0f);
        else
            glClearColor(0.5f, 0.7f, 0.9f, 1.0f);
        glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

        shader.use();
        shader.setBool("isNight", isNightMode);
        shader.setVec3("fogColor", glm::vec3(0.05f, 0.08f, 0.15f));

        shader.setFloat("fogNear", 15.0f);
        shader.setFloat("fogFar", 150.0f);

        static float lastFrameTime = glfwGetTime();
        float currentFrameTime = glfwGetTime();
        float deltaTime = currentFrameTime - lastFrameTime;
        lastFrameTime = currentFrameTime;

        // ImGui::Begin("Camera Director");
        // ImGui::SliderFloat("Camera X (L/R)", &camx, -30.0f, 30.0f);
        // ImGui::SliderFloat("Camera Y (Up/Dn)", &camy, -10.0f, 60.0f);
        // ImGui::SliderFloat("Camera Z (Fwd/Back)", &camz, -50.0f, 50.0f);
        // ImGui::End();
        glm::mat4 view = glm::mat4(1.0f);
        if (cur_camera_mode == CINEMATIC_CAM)
        {
            float time = glfwGetTime();

            float orbitSpeed = 0.15f;
            float orbitRadius = 35.0f;

            camx = sin(time * orbitSpeed) * orbitRadius;
            camz = cos(time * orbitSpeed) * orbitRadius;

            camy = 25.0f + sin(time * 0.1f) * 10.0f;

            glm::vec3 camPos = glm::vec3(camx, camy, camz);

            view = glm::lookAt(
                camPos,
                car.position,
                glm::vec3(0.0f, 1.0f, 0.0f));
        }
        else if (cur_camera_mode == SKY_CAM)
        {
            camx = 0.0f, camy = 60.0f, camz = 0.625f;
            view = glm::lookAt(
                glm::vec3(camx, camy, camz), // camera position
                glm::vec3(0.0f, 0.0f, 0.0f), // look at
                glm::vec3(0.0f, 1.0f, 0.0f)  // up vector
            );
        }
        else if (cur_camera_mode == GROUND_CAM)
        {
            Building &b = buildings[buildingcamchosen];

            glm::vec3 toRoad = glm::normalize(glm::vec3(0.0f, 0.0f, 0.0f) - b.position);

            glm::vec3 camPos = b.position + (toRoad * 3.0f);
            camPos.y = (b.scale.y / 2.0f) + 1.0f;

            glm::vec3 baseDir = glm::normalize(glm::vec3(0.0f, 0.0f, 0.0f) - camPos);

            camYaw = glm::clamp(camYaw, -30.0f, 30.0f);

            glm::mat4 rot = glm::rotate(glm::mat4(1.0f), glm::radians(camYaw), glm::vec3(0.0f, 1.0f, 0.0f));
            glm::vec3 finalDir = glm::vec3(rot * glm::vec4(baseDir, 0.0f));

            view = glm::lookAt(
                camPos,
                camPos + finalDir,
                glm::vec3(0.0f, 1.0f, 0.0f));
            camx = camPos.x;
            camy = camPos.y;
            camz = camPos.z;
        }
        else if (cur_camera_mode == LIGHT_CAM)
        {
            Building &b = buildings[buildingcamchosen];
            glm::vec2 dir2D = glm::normalize(glm::vec2(b.position.x, b.position.z));
            glm::vec3 outward = glm::vec3(dir2D.x, 0.0f, dir2D.y);
            glm::vec3 inward = -outward;

            float poleHeight = 1.0f;
            float halfExtent =
                abs(inward.x) * (b.scale.x / 2.0f) +
                abs(inward.z) * (b.scale.z / 2.0f);

            // Slight inset so it stays on roof
            float margin = 0.2f;

            glm::vec3 polePos = b.position + inward * (halfExtent - margin);
            // glm::vec3 polePos = b.position + inward * (b.scale.x * 0.5f - 0.2f);
            polePos.y = b.scale.y + (poleHeight / 2.0f);

            glm::vec3 poleTop = polePos + glm::vec3(0.0f, poleHeight / 2.0f - 0.04f, 0.0f);
            float armLength = 1.5f;
            glm::vec3 lightPos = poleTop + inward * armLength;

            glm::vec3 target = glm::vec3(dir2D.x * trackRadius, 0.0f, dir2D.y * trackRadius);
            glm::vec3 baseDir = glm::normalize(target - lightPos);

            float time = glfwGetTime();
            float swing = 15.0f * sin(time * 0.7f + b.lightPhase);
            glm::mat4 swingRot = glm::rotate(glm::mat4(1.0f), glm::radians(swing), glm::vec3(0, 1, 0));
            glm::vec3 finalDir = glm::normalize(glm::vec3(swingRot * glm::vec4(baseDir, 0.0f)));

            glm::vec3 camPos = lightPos + (finalDir * 0.3f) - glm::vec3(0.0f, 0.2f, 0.0f);

            camx = camPos.x;
            camy = camPos.y;
            camz = camPos.z;

            glm::vec3 worldUp = glm::vec3(0.0f, 1.0f, 0.0f);
            glm::vec3 right = glm::normalize(glm::cross(worldUp, finalDir));
            glm::vec3 safeUp = glm::cross(finalDir, right);

            view = glm::lookAt(
                camPos,
                camPos + finalDir,
                safeUp);
        }
        else if (cur_camera_mode == HELI_CAM)
        {
            glm::vec3 baseOffset = 7.0f * car.direction;
            glm::mat4 rot = glm::rotate(glm::mat4(1.0f), glm::radians(heliYaw), glm::vec3(0.0f, 1.0f, 0.0f));
            glm::vec3 rotatedOffset = glm::vec3(rot * glm::vec4(baseOffset, 0.0f));

            glm::vec3 camPos = car.position + glm::vec3(0.0f, 4.0f, 0.0f) + rotatedOffset;
            camx = camPos.x, camy = camPos.y, camz = camPos.z;
            view = glm::lookAt(
                camPos,
                car.position,
                glm::vec3(0.0f, 1.0f, 0.0f));
        }
        else if (cur_camera_mode == CAR_CAM)
        {
            camx = car.position.x, camy = car.position.y + 2.0f, camz = car.position.z;
            view = glm::lookAt(
                glm::vec3(camx, camy, camz),
                car.position - 5.0f * car.direction,
                glm::vec3(0.0f, 1.0f, 0.0f));
        }

        glm::mat4 projection = glm::perspective(
            glm::radians(45.0f),
            (float)SCR_WIDTH / SCR_HEIGHT,
            0.1f,
            100.0f);

        glm::vec3 prevPos = car.position;
        glm::vec3 prevDir = car.direction;
        float prevSpeed = car.speed;
        float prevWheelRot = car.wheelRotation;
        float prevRotAngle = car.rotationAngle;

        processInput(window, car);
        car.update();

        bool collided = checkWallCollision(car) || checkBuildingCollision(car, buildings) || checkTreeCollision(car) || checkStreetLightCollision(car, perimeterLights);

        if (collided)
        {
            gameOver = true;
            car.position = prevPos;
            car.direction = prevDir;
            car.wheelRotation = prevWheelRot;
            car.rotationAngle = prevRotAngle;

            car.speed = 0.0f;
        }
        fanAngle += deltaTime * fanSpeed * 100.0f;

        shader.use();

        glActiveTexture(GL_TEXTURE0);
        shader.setInt("texture1", 0);

        glm::mat4 identity = glm::mat4(1.0f);
        shader.setMat4("model", identity);
        shader.setMat4("view", view);
        shader.setMat4("projection", projection);
        // shader.setVec4("ourColour", 0.2f, 0.6f, 1.0f, 1.0f); // blue car

        shader.setVec3("dirLight.direction", -0.2f, -1.0f, -0.3f);
        if (isNightMode)
        {
            shader.setVec3("dirLight.ambient", 0.01f, 0.01f, 0.02f);
            shader.setVec3("dirLight.diffuse", 0.05f, 0.05f, 0.1f);
            shader.setVec3("dirLight.specular", 0.05f, 0.05f, 0.1f);
        }
        else
        {
            shader.setVec3("dirLight.ambient", 0.3f, 0.3f, 0.30f);
            shader.setVec3("dirLight.diffuse", 0.8f, 0.8f, 0.7f);
            shader.setVec3("dirLight.specular", 0.2f, 0.2f, 0.2f);
        }
        // remember to fix buildings too close issue
        int numLights = buildings.size() + perimeterLights.size();
        shader.setInt("numPointLights", min(numLights, 13));
        int lightindex = 0;
        for (auto &b : buildings)
        {
            glm::vec2 dir2D = glm::normalize(glm::vec2(b.position.x, b.position.z));
            glm::vec3 outward = glm::vec3(dir2D.x, 0.0f, dir2D.y);
            glm::vec3 inward = -outward;

            float poleHeight = 1.0f;
            glm::vec3 polePos = b.position + inward * (b.scale.z * 0.5f - 0.2f);
            polePos.y = b.scale.y + (poleHeight / 2.0f); // Base sits exactly on roof

            glm::mat4 pole = glm::mat4(1.0f);
            pole = glm::translate(pole, polePos);
            pole = glm::scale(pole, glm::vec3(0.08f, poleHeight, 0.08f));

            shader.setMat4("model", pole);
            shader.setVec4("ourColour", 0.2f, 0.2f, 0.2f, 1.0f);
            shader.setFloat("specularStrength", 0.1f);
            shader.setFloat("shininess", 8.0f);
            cubeMesh.draw();

            glm::vec3 poleTop = polePos + glm::vec3(0.0f, poleHeight / 2.0f - 0.04f, 0.0f);
            float armLength = 1.5f;
            glm::vec3 armPos = poleTop + inward * (armLength / 2.0f);

            glm::mat4 arm = glm::mat4(1.0f);
            arm = glm::translate(arm, armPos);
            float yaw = atan2(inward.x, inward.z);
            arm = glm::rotate(arm, yaw, glm::vec3(0, 1, 0));
            arm = glm::scale(arm, glm::vec3(0.06f, 0.06f, armLength));

            shader.setMat4("model", arm);
            shader.setVec4("ourColour", 0.25f, 0.25f, 0.25f, 1.0f);
            cubeMesh.draw();

            glm::vec3 lightPos = poleTop + inward * armLength;
            float streetlightIntensity = isNightMode ? 1.0f : 0.0f;
            string base = "pointLights[" + to_string(lightindex) + "]";
            shader.setVec3(base + ".position", lightPos);
            shader.setVec3(base + ".ambient", 0.01f * b.lightColor * streetlightIntensity);
            shader.setVec3(base + ".diffuse", 0.5f * b.lightColor * streetlightIntensity);
            shader.setVec3(base + ".specular", 2.0f * glm::vec3(1.0f * streetlightIntensity));
            shader.setFloat(base + ".constant", 1.0f);
            shader.setFloat(base + ".linear", 0.03f);
            shader.setFloat(base + ".quadratic", 0.01f);
            lightindex++;

            glm::vec3 target = glm::vec3(dir2D.x * trackRadius, 0.0f, dir2D.y * trackRadius);
            glm::vec3 baseDir = glm::normalize(target - lightPos);

            float time = glfwGetTime();
            float swing = 15.0f * sin(time * 0.7f + b.lightPhase);

            glm::mat4 swingRot = glm::rotate(glm::mat4(1.0f), glm::radians(swing), glm::vec3(0, 1, 0));
            glm::vec3 finalDir = glm::normalize(glm::vec3(swingRot * glm::vec4(baseDir, 0.0f)));

            glm::vec3 up = glm::vec3(0, 1, 0);
            glm::vec3 right = glm::normalize(glm::cross(up, finalDir));
            glm::vec3 newUp = glm::cross(finalDir, right);

            glm::mat4 rot = glm::mat4(1.0f);
            rot[0] = glm::vec4(right, 0.0f);
            rot[1] = glm::vec4(newUp, 0.0f);
            rot[2] = glm::vec4(finalDir, 0.0f);

            glm::mat4 model = glm::translate(glm::mat4(1.0f), lightPos) * rot;
            model = glm::scale(model, glm::vec3(0.2f, 0.2f, 0.4f));

            shader.setMat4("model", model);
            shader.setVec4("ourColour", b.lightColor.r * 1.5f, b.lightColor.g * 1.5f, b.lightColor.b * 1.5f, 1.0f);
            cubeMesh.draw();
        }
        float poleH = 4.0f;
        for (auto &pl : perimeterLights)
        {
            glm::vec3 poleBase = pl.position;
            poleBase.y = poleH / 2.0f;

            glm::mat4 pole = glm::translate(glm::mat4(1.0f), poleBase);
            pole = glm::scale(pole, glm::vec3(0.1f, poleH, 0.1f));
            shader.setMat4("model", pole);
            shader.setVec4("ourColour", 0.2f, 0.2f, 0.2f, 1.0f);
            shader.setFloat("specularStrength", 0.1f);
            shader.setFloat("shininess", 8.0f);
            cubeMesh.draw();

            glm::vec3 armPos = poleBase + glm::vec3(0.0f, poleH / 2.0f, 0.0f) + glm::vec3(pl.direction.x, 0.0f, pl.direction.z) * 0.75f;
            glm::mat4 arm = glm::translate(glm::mat4(1.0f), armPos);
            float yaw = atan2(pl.direction.x, pl.direction.z);
            arm = glm::rotate(arm, yaw, glm::vec3(0, 1, 0));
            arm = glm::scale(arm, glm::vec3(0.07f, 0.07f, 1.5f));
            shader.setMat4("model", arm);
            shader.setVec4("ourColour", 0.25f, 0.25f, 0.25f, 1.0f);
            cubeMesh.draw();

            glm::vec3 lightPos = poleBase + glm::vec3(0.0f, poleH / 2.0f - 0.05f, 0.0f) + glm::vec3(pl.direction.x, 0.0f, pl.direction.z) * 1.5f;
            glm::mat4 head = glm::translate(glm::mat4(1.0f), lightPos);
            head = glm::scale(head, glm::vec3(0.25f, 0.15f, 0.4f));
            shader.setMat4("model", head);
            shader.setVec4("ourColour", 1.0f, 0.95f, 0.7f, 1.0f);
            cubeMesh.draw();

            if (lightindex < 13)
            {
                float intensity = isNightMode ? 1.0f : 0.0f;
                string base = "pointLights[" + to_string(lightindex) + "]";
                shader.setVec3(base + ".position", lightPos);
                shader.setVec3(base + ".ambient", glm::vec3(0.01f) * intensity);
                shader.setVec3(base + ".diffuse", glm::vec3(1.0f, 0.9f, 0.6f) * intensity);
                shader.setVec3(base + ".specular", glm::vec3(1.0f) * intensity);
                shader.setFloat(base + ".constant", 1.0f);
                shader.setFloat(base + ".linear", 0.04f);
                shader.setFloat(base + ".quadratic", 0.012f);
                lightindex++;
            }
        }
        glm::mat4 worldModel = glm::mat4(1.0f);
        worldModel = glm::translate(worldModel, glm::vec3(0.0f, -0.05f, 0.0f));
        shader.setMat4("model", worldModel);
        shader.setVec4("ourColour", 0.02f, 0.47f, 0.03f, 1.0f);
        shader.setBool("isRoad", false);
        shader.setFloat("specularStrength", 0.0f);

        shader.setBool("useTexture", true);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, grassTex);

        worldMesh.draw();
        shader.setBool("useTexture", false);
        glm::vec3 cameraPos = glm::vec3(camx, camy, camz);

        shader.setFloat("specularStrength", 1.5f);
        shader.setFloat("shininess", 128.0f);
        shader.setVec3("viewPos", cameraPos);
        shader.setBool("useTexture", false);
        car.draw(shader, cubeMesh, wheelMesh);

        shader.setVec4("ourColour", 0.1f, 0.1f, 0.12f, 1.0f);
        shader.setFloat("specularStrength", 0.2f);
        shader.setFloat("shininess", 4.0f);
        glm::mat4 trackModel = glm::mat4(1.0f);
        shader.setMat4("model", trackModel);
        shader.setBool("isRoad", true);
        shader.setBool("useTexture", true);
        glActiveTexture(GL_TEXTURE0);
        glBindTexture(GL_TEXTURE_2D, asphaltTex);
        trackMesh.draw();
        outerTrackMesh.draw();
        laneMesh.draw();
        shader.setBool("useTexture", false);
        shader.setBool("isRoad", false);
        shader.setVec4("ourColour", 0.6f, 0.6f, 0.6f, 1.0f);
        shader.setFloat("specularStrength", 0.2f);
        shader.setFloat("shininess", 16.0f);

        // left wall
        glm::mat4 wall = glm::mat4(1.0f);
        wall = glm::translate(wall, glm::vec3(worldMinX, wallHeight / 2, 0.0f));
        wall = glm::scale(wall, glm::vec3(wallThickness, wallHeight, worldMaxZ - worldMinZ));
        shader.setMat4("model", wall);
        cubeMesh.draw();

        // right wall
        wall = glm::mat4(1.0f);
        wall = glm::translate(wall, glm::vec3(worldMaxX, wallHeight / 2, 0.0f));
        wall = glm::scale(wall, glm::vec3(wallThickness, wallHeight, worldMaxZ - worldMinZ));
        shader.setMat4("model", wall);
        cubeMesh.draw();

        // front wall
        wall = glm::mat4(1.0f);
        wall = glm::translate(wall, glm::vec3(0.0f, wallHeight / 2, worldMaxZ));
        wall = glm::scale(wall, glm::vec3(worldMaxX - worldMinX, wallHeight, wallThickness));
        shader.setMat4("model", wall);
        cubeMesh.draw();

        // back wall
        wall = glm::mat4(1.0f);
        wall = glm::translate(wall, glm::vec3(0.0f, wallHeight / 2, worldMinZ));
        wall = glm::scale(wall, glm::vec3(worldMaxX - worldMinX, wallHeight, wallThickness));
        shader.setMat4("model", wall);
        cubeMesh.draw();

        shader.setBool("isBuilding", true);

        for (auto &b : buildings)
        {
            glm::vec3 toRoad = glm::normalize(glm::vec3(0, 0, 0) - b.position);
            float angleToRoad = atan2(toRoad.x, toRoad.z);

            glm::mat4 model = glm::mat4(1.0f);
            model = glm::translate(model, b.position);
            model = glm::rotate(model, angleToRoad, glm::vec3(0, 1, 0));
            model = glm::scale(model, b.scale);

            shader.setMat4("model", model);
            shader.setVec4("ourColour", b.color.x, b.color.y, b.color.z, 1.0f);

            shader.setVec3("buildingScale", b.scale);

            // matte surface
            shader.setFloat("specularStrength", 0.1f);
            shader.setFloat("shininess", 8.0f);

            shader.setBool("useTexture", true);

            glActiveTexture(GL_TEXTURE0);

            if (b.type == 0)
                glBindTexture(GL_TEXTURE_2D, brickTex);
            else if (b.type == 1)
                glBindTexture(GL_TEXTURE_2D, woodTex);
            else
                glBindTexture(GL_TEXTURE_2D, glassTex);

            cubeMesh.draw();
        }
        shader.setBool("isBuilding", false);
        shader.setBool("useTexture", false);
        for (auto &b : buildings)
        {
            glm::vec3 toRoad = glm::normalize(glm::vec3(0, 0, 0) - b.position);
            float angleToRoad = atan2(toRoad.x, toRoad.z);

            glm::mat4 stand = glm::mat4(1.0f);
            stand = glm::translate(stand, b.position);
            stand = glm::rotate(stand, angleToRoad, glm::vec3(0, 1, 0));
            stand = glm::translate(stand, glm::vec3(0.0f, b.scale.y / 2.0f + 0.25f, 0.0f));
            stand = glm::scale(stand, glm::vec3(0.6f, 0.5f, 0.6f));

            shader.setMat4("model", stand);
            shader.setVec4("ourColour", 0.3f, 0.3f, 0.3f, 1.0f);
            cubeMesh.draw();

            glm::vec3 fanBasePos = b.position + glm::vec3(0.0f, b.scale.y / 2.0f + 0.6f, 0.0f);

            glm::mat4 hub = glm::mat4(1.0f);
            hub = glm::translate(hub, fanBasePos);
            hub = glm::scale(hub, glm::vec3(0.25f, 0.15f, 0.25f));

            shader.setMat4("model", hub);
            shader.setVec4("ourColour", 0.3f, 0.3f, 0.3f, 1.0f);
            shader.setFloat("specularStrength", 0.5f);
            shader.setFloat("shininess", 32.0f);
            cubeMesh.draw();

            int bladeCount = 4;
            float bladeLength = 1.2f;
            float bladeWidth = 0.18f;

            for (int i = 0; i < bladeCount; i++)
            {
                float angle = fanAngle * (50.0f + b.fanSpeed * 200.0f) + (i * (360.0f / bladeCount));

                glm::mat4 blade = glm::mat4(1.0f);
                blade = glm::translate(blade, fanBasePos);

                // rotate around center
                blade = glm::rotate(blade, glm::radians(angle), glm::vec3(0, 1, 0));

                // move outward
                blade = glm::translate(blade, glm::vec3(0.0f, 0.0f, bladeLength * 0.5f));

                // flatten + shape
                blade = glm::scale(blade, glm::vec3(bladeWidth, 0.03f, bladeLength));

                shader.setMat4("model", blade);
                shader.setVec4("ourColour", 0.6f, 0.6f, 0.6f, 1.0f);
                shader.setFloat("specularStrength", 0.3f);
                shader.setFloat("shininess", 16.0f);

                cubeMesh.draw();
            }
        }
        shader.setBool("useTexture", false);

        drawTree(shader, cubeMesh, wheelMesh, glm::vec3(0.0f, 0.0f, 0.0f), barkTex, leavesTex);

        ImGui::Render();
        ImGui_ImplOpenGL3_RenderDrawData(ImGui::GetDrawData());

        glfwSwapBuffers(window);
        glfwPollEvents();
    }
    ImGui_ImplOpenGL3_Shutdown();
    ImGui_ImplGlfw_Shutdown();
    ImGui::DestroyContext();
    glfwTerminate();
    return 0;
}

void framebuffer_size_callback(GLFWwindow *window, int width, int height)
{
    glViewport(0, 0, width, height);
}


bool checkWallCollision(Car &car)
{
    glm::vec3 forward = glm::normalize(car.direction);
    glm::vec3 right = glm::normalize(glm::cross(forward, glm::vec3(0, 1, 0)));

    float carHalfX = 1.0f;
    float carHalfZ = 2.0f;

    glm::vec3 corners[4] = {
        car.position + forward * carHalfZ + right * carHalfX, // front right
        car.position + forward * carHalfZ - right * carHalfX, // front left
        car.position - forward * carHalfZ + right * carHalfX, // back right
        car.position - forward * carHalfZ - right * carHalfX  // back left
    };

    float minX = worldMinX + (wallThickness / 2.0f);
    float maxX = worldMaxX - (wallThickness / 2.0f);
    float minZ = worldMinZ + (wallThickness / 2.0f);
    float maxZ = worldMaxZ - (wallThickness / 2.0f);

    for (int i = 0; i < 4; i++)
    {
        if (corners[i].x < minX || corners[i].x > maxX ||
            corners[i].z < minZ || corners[i].z > maxZ)
        {
            return true;
        }
    }

    return false;
}

bool checkTreeCollision(Car &car)
{
    glm::vec3 cForward = glm::normalize(car.direction);
    glm::vec3 cRight = glm::normalize(glm::cross(cForward, glm::vec3(0, 1, 0)));

    float carHalfX = 1.0f;
    float carHalfZ = 2.0f;

    float treeHalfX = 0.75f;
    float treeHalfZ = 0.75f;

    glm::vec3 treePos = glm::vec3(0.0f, 0.0f, 0.0f);
    glm::vec3 treeRight = glm::vec3(1.0f, 0.0f, 0.0f);
    glm::vec3 treeForward = glm::vec3(0.0f, 0.0f, 1.0f);

    glm::vec3 d = car.position - treePos;
    d.y = 0.0f;

    glm::vec3 axes[4] = {cRight, cForward, treeRight, treeForward};

    for (int i = 0; i < 4; i++)
    {
        glm::vec3 &ax = axes[i];

        float carProj = carHalfX * abs(glm::dot(cRight, ax)) + carHalfZ * abs(glm::dot(cForward, ax));

        float treeProj = treeHalfX * abs(glm::dot(treeRight, ax)) + treeHalfZ * abs(glm::dot(treeForward, ax));

        float dist = abs(glm::dot(d, ax));

        if (dist > carProj + treeProj + epsilon)
            return false;
    }

    return true;
}

bool checkBuildingCollision(Car &car, vector<Building> &buildings)
{
    glm::vec3 cForward = glm::normalize(car.direction);
    glm::vec3 cRight = glm::normalize(glm::cross(cForward, glm::vec3(0, 1, 0)));

    float carHalfX = 1.0f;
    float carHalfZ = 2.0f;

    for (auto &b : buildings)
    {
        glm::vec3 bForward = glm::normalize(glm::vec3(0.0f, 0.0f, 0.0f) - b.position);
        glm::vec3 bRight = glm::normalize(glm::cross(bForward, glm::vec3(0, 1, 0)));

        float bHalfX = b.scale.x / 2.0f;
        float bHalfZ = b.scale.z / 2.0f;

        glm::vec3 d = car.position - b.position;
        d.y = 0.0f;

        glm::vec3 axes[4] = {cRight, cForward, bRight, bForward};

        bool separated = false;
        for (int i = 0; i < 4; i++)
        {
            glm::vec3 &ax = axes[i];

            float carProj = carHalfX * abs(glm::dot(cRight, ax)) + carHalfZ * abs(glm::dot(cForward, ax));

            float bldProj = bHalfX * abs(glm::dot(bRight, ax)) + bHalfZ * abs(glm::dot(bForward, ax));

            float dist = abs(glm::dot(d, ax));

            if (dist > carProj + bldProj + epsilon)
            {
                separated = true;
                break;
            }
        }

        if (!separated)
            return true;
    }

    return false;
}
bool checkStreetLightCollision(Car &car, vector<StreetLight> &perimeterLights)
{
    glm::vec3 cForward = glm::normalize(car.direction);
    glm::vec3 cRight = glm::normalize(glm::cross(cForward, glm::vec3(0, 1, 0)));

    float carHalfX = 1.0f;
    float carHalfZ = 2.0f;

    // Pole is 0.1 wide (scale x/z = 0.1), so half-extent = 0.05
    float poleHalf = 0.05f;

    // World-axis unit vectors for the pole (it never rotates)
    glm::vec3 poleRight = glm::vec3(1.0f, 0.0f, 0.0f);
    glm::vec3 poleForward = glm::vec3(0.0f, 0.0f, 1.0f);

    for (auto &pl : perimeterLights)
    {
        // Pole base is at pl.position with y = poleH/2, but XZ center is pl.position
        glm::vec3 polePos = glm::vec3(pl.position.x, 0.0f, pl.position.z);

        glm::vec3 d = car.position - polePos;
        d.y = 0.0f;

        glm::vec3 axes[4] = {cRight, cForward, poleRight, poleForward};

        bool separated = false;
        for (int i = 0; i < 4; i++)
        {
            glm::vec3 &ax = axes[i];

            float carProj = carHalfX * abs(glm::dot(cRight, ax)) + carHalfZ * abs(glm::dot(cForward, ax));
            float poleProj = poleHalf * abs(glm::dot(poleRight, ax)) + poleHalf * abs(glm::dot(poleForward, ax));
            float dist = abs(glm::dot(d, ax));

            if (dist > carProj + poleProj + epsilon)
            {
                separated = true;
                break;
            }
        }

        if (!separated)
            return true;
    }

    return false;
}
void drawTree(Shader &shader, Mesh &cubeMesh, Mesh &wheelMesh, glm::vec3 position, unsigned int barkTex, unsigned int leavesTex)
{
    shader.setBool("useTexture", true);

    glActiveTexture(GL_TEXTURE0);
    glBindTexture(GL_TEXTURE_2D, barkTex);

    shader.setFloat("specularStrength", 0.0f); // Bark isn't shiny
    shader.setFloat("shininess", 2.0f);

    glm::mat4 trunk = glm::mat4(1.0f);
    trunk = glm::translate(trunk, position + glm::vec3(0.0f, 2.0f, 0.0f));
    trunk = glm::rotate(trunk, glm::radians(90.0f), glm::vec3(1.0f, 0.0f, 0.0f));
    trunk = glm::scale(trunk, glm::vec3(1.5f, 1.5f, 14.0f));
    shader.setMat4("model", trunk);
    wheelMesh.draw();

    glBindTexture(GL_TEXTURE_2D, leavesTex);
    shader.setFloat("specularStrength", 0.05f); // Leaves have very little shine

    glm::mat4 canopy1 = glm::mat4(1.0f);
    canopy1 = glm::translate(canopy1, position + glm::vec3(0.0f, 3.5f, 0.0f));
    canopy1 = glm::scale(canopy1, glm::vec3(4.0f, 2.0f, 4.0f));
    shader.setMat4("model", canopy1);
    cubeMesh.draw();

    glm::mat4 canopy2 = glm::mat4(1.0f);
    canopy2 = glm::translate(canopy2, position + glm::vec3(0.0f, 5.0f, 0.0f));
    canopy2 = glm::rotate(canopy2, glm::radians(45.0f), glm::vec3(0.0f, 1.0f, 0.0f));
    canopy2 = glm::scale(canopy2, glm::vec3(2.8f, 2.0f, 2.8f));
    shader.setMat4("model", canopy2);
    cubeMesh.draw();

    glm::mat4 canopy3 = glm::mat4(1.0f);
    canopy3 = glm::translate(canopy3, position + glm::vec3(0.0f, 6.5f, 0.0f));
    canopy3 = glm::scale(canopy3, glm::vec3(1.8f, 1.8f, 1.8f));
    shader.setMat4("model", canopy3);
    cubeMesh.draw();

    shader.setBool("useTexture", false);
}

void processInput(GLFWwindow *window, Car &car)
{
    if (!gameOver)
    {
        if (glfwGetKey(window, GLFW_KEY_W) == GLFW_PRESS)
            car.speed -= 0.001f;

        if (glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS)
            car.speed += 0.001f;

        brakePressed = glfwGetKey(window, GLFW_KEY_S) == GLFW_PRESS;

        if (abs(car.speed) < 0.0001f)
            car.speed = 0.0f;

        // clamp speed
        car.speed = glm::clamp(car.speed, -5.0f, 5.0f);

        float turnSpeed = 0.02f;

        if (glfwGetKey(window, GLFW_KEY_A) == GLFW_PRESS)
        {
            float angle = turnSpeed;
            glm::mat4 rot = glm::rotate(glm::mat4(1.0f), angle, glm::vec3(0, 1, 0));
            car.direction = glm::vec3(rot * glm::vec4(car.direction, 0.0f));
        }

        if (glfwGetKey(window, GLFW_KEY_D) == GLFW_PRESS)
        {
            float angle = -turnSpeed;
            glm::mat4 rot = glm::rotate(glm::mat4(1.0f), angle, glm::vec3(0, 1, 0));
            car.direction = glm::vec3(rot * glm::vec4(car.direction, 0.0f));
        }
        car.direction = glm::normalize(car.direction);

        if (glfwGetKey(window, GLFW_KEY_UP) == GLFW_PRESS)
            fanSpeed += 0.0005f;

        if (glfwGetKey(window, GLFW_KEY_DOWN) == GLFW_PRESS)
            fanSpeed -= 0.0005f;
        fanSpeed = glm::clamp(fanSpeed, 0.0f, 0.5f);

        static bool hLast = false;
        static bool nLast = false;

        bool hNow = glfwGetKey(window, GLFW_KEY_H) == GLFW_PRESS;
        bool nNow = glfwGetKey(window, GLFW_KEY_N) == GLFW_PRESS;

        if (hNow && !hLast)
            headlightsOn = !headlightsOn;

        if (nNow && !nLast)
            isNightMode = !isNightMode;

        hLast = hNow;
        nLast = nNow;
    }

    if (glfwGetKey(window, GLFW_KEY_SPACE) == GLFW_PRESS)
    {
        car.position = glm::vec3(trackRadius, 0.6f, 0.0f);
        car.direction = glm::vec3(0.0f, 0.0f, 1.0f);
        car.speed = 0.00f;
        gameOver = false;
    }
    if (cur_camera_mode == GROUND_CAM && glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
        camYaw += 1.0f;

    if (cur_camera_mode == GROUND_CAM && glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
        camYaw -= 1.0f;

    float rotSpeed = 1.0f;
    if (glfwGetKey(window, GLFW_KEY_LEFT) == GLFW_PRESS)
        heliYaw += rotSpeed;
    else if (glfwGetKey(window, GLFW_KEY_RIGHT) == GLFW_PRESS)
        heliYaw -= rotSpeed;
    else
        heliYaw = glm::mix(heliYaw, 0.0f, 0.05f);
    heliYaw = glm::clamp(heliYaw, -30.0f, 30.0f);

    if (glfwGetKey(window, GLFW_KEY_0) == GLFW_PRESS)
        cur_camera_mode = 0;
    if (glfwGetKey(window, GLFW_KEY_1) == GLFW_PRESS)
        cur_camera_mode = 1;
    if (glfwGetKey(window, GLFW_KEY_2) == GLFW_PRESS)
        cur_camera_mode = 2;
    if (glfwGetKey(window, GLFW_KEY_3) == GLFW_PRESS)
        cur_camera_mode = 3;
    if (glfwGetKey(window, GLFW_KEY_4) == GLFW_PRESS)
        cur_camera_mode = 4;
    if (glfwGetKey(window, GLFW_KEY_5) == GLFW_PRESS)
        cur_camera_mode = 5;

    static bool bLast = false;
    bool bNow = glfwGetKey(window, GLFW_KEY_B) == GLFW_PRESS;

    if (bNow && !bLast)
    {
        buildingcamchosen--;
        if (buildingcamchosen < 0)
            buildingcamchosen += numBuildings;
        buildingcamchosen %= numBuildings;
    }
    bLast = bNow;
}

