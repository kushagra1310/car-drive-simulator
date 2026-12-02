# Car Drive Simulator

A sleek, 3D driving simulation built from scratch using C++ and OpenGL. Drive a customized car around a stylized city track, featuring dynamic lighting, atmospheric fog, procedural road markings, and interactive camera systems.

## Key Features
* **Custom Sports Car:** Built from geometric primitives, featuring a glossy clear-coat finish, dark tinted windows, spoked silver rims that roll with the car, brake lights, and a carbon-fiber style spoiler.
* **Dynamic Lighting Engine:**
  * **Headlights (Spotlights):** The car projects dual headlight beams into the fog to illuminate the road ahead, and the lamps themselves glow when seen from the front. Tail lights glow at night and flare up when braking.
  * **Streetlights (Point Lights):** Buildings carry swinging rooftop lamps, and lamp posts line the outer road. At night they glow and cast warm light onto the track.
  * **Sun / Moonlight (Directional Light):** A directional light whose colour and strength change between day and night.
* **Atmospheric Depth:** Distance fog in the fragment shader, matched to the sky colour, blends the ground plane seamlessly into the horizon.
* **Procedural Road Markings:** The dashed centre lines and solid edge lines are generated in the fragment shader from the road's UV coordinates, on top of the asphalt texture, with the same dash length on every road.
* **Procedural Buildings:** Randomly sized brick, wood and glass buildings with windows that light up at night and rooftop fans.
* **Collision & Physics:** Frame-rate independent driving model with speed-dependent steering. Collisions use oriented bounding boxes (separating-axis test). Hitting a wall, building, the tree or a lamp post triggers a "CRASHED!" game-over state.
* **Director Cameras:** 6 camera modes, including chase cams, spectator views and a cinematic orbit.
* **Day/Night Mode:** Both Day and Night Modes are supported with appropriate lighting and surroundings.
---

## Control Guide

### **Vehicle Controls**
| Key | Action |
| :--- | :--- |
| **W** | Accelerate forward |
| **S** | Brake / Reverse |
| **A** | Steer Left |
| **D** | Steer Right |
| **H** | Headlights Toggle |
| **SPACE** | **Reset Car** (use this to restart after a crash) |

### **Environment & Camera Controls**
| Key | Action |
| :--- | :--- |
| **0 - 5** | Switch camera (see below) |
| **UP Arrow** | Increase building fan rotation speed |
| **DOWN Arrow** | Decrease building fan rotation speed |
| **LEFT / RIGHT Arrow** | Pan the **Ground Cam**, or swing the **Heli Cam** around the car |
| **N** | Day/Night toggle |
| **B** | Select next building for Ground / Light Cam |
| **ESC** | Quit |

---

## Camera Modes (Press 0 - 5)

* **`0` - Sky Cam:** A high-altitude, top-down view of the entire track.
* **`1` - Car Cam:** A classic 3rd-person chase camera mounted right behind the car.
* **`2` - Ground Cam:** A spectator view from just in front of the selected building, looking across the track. (Use `Left/Right` arrows to pan your head.)
* **`3` - Light Cam:** A dynamic, swinging camera mounted to the rooftop lamp of the selected building.
* **`4` - Heli Cam:** A high-angle helicopter chase camera tracking the car from above. (Use `Left/Right` to swing it around the car.)
* **`5` - Cinematic Cam:** A hovering camera that orbits the track while following the car. This is the default view.

The Car Cam and Heli Cam never end up inside a building, wall or the tree: when scenery would block the view of the car they move in closer and higher, and ease back out once it is clear.

---

## Building and Running

### Prerequisites
* A C++17 compiler (g++ or clang++) and `make`
* GLFW 3 development files (e.g. `sudo apt install libglfw3-dev` on Debian/Ubuntu)
* An OpenGL 3.3 capable driver

GLAD, GLM, Dear ImGui and stb_image are vendored in `third_party/`.

### Build & run
From the repository root:

1) Compile: `make`
2) Run: `./game` (or `make run`)

The game finds its `assets/` directory next to the executable, so it can be launched from any working directory.

---

## Project Layout

```
assets/
  shaders/        scene.vert/.frag (lit scene), glow.vert/.frag (lamp halos)
  textures/       brick, wood, glass, grass, asphalt, bark, leaves
src/
  main.cpp        entry point
  app/            App: window, GL context, ImGui, main loop
  core/           asset path resolution
  game/           simulation state, independent of rendering
    Config.h        every tunable constant
    Car             car state and driving model
    World           buildings, street lights, roof lamps, collision
    Collision       oriented-box separating-axis test
    Camera          the six camera modes; chase cameras avoid the scenery
    Input           keyboard handling
    Simulation      per-frame update and crash handling
  render/         OpenGL code
    Shader, Mesh, Texture   RAII wrappers around GL objects
    Geometry                procedural mesh generators
    SceneRenderer           draws a GameState
  ui/             ImGui HUD
third_party/      glad, glm, imgui, stb_image
```
