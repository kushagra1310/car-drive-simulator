# Car Drive Simulator

A sleek, 3D driving simulation built from scratch using C++ and OpenGL. Drive a customized car around a stylized twilight city track, featuring dynamic lighting, atmospheric fog, procedural road markings, and interactive camera systems.

## Key Features
* **Custom Sports Car:** Built from geometric primitives, featuring a glossy clear-coat finish, dark tinted windows, silver rims, and a carbon-fiber style spoiler.
* **Dynamic Lighting Engine:** * **Headlights (Spotlights):** The car projects dual headlight beams into the fog to illuminate the road ahead.
  * **Streetlights (Point Lights):** Procedural buildings feature swinging streetlamps that cast warm light onto the track.
  * **Moonlight (Directional Light):** A soft, cool directional light illuminates the dark green world floor.
* **Atmospheric Depth:** Implements distance fog in the fragment shader to blend the ground plane seamlessly into the deep twilight sky, preventing the "endless void" effect.
* **Procedural Texturing:** The dashed center lines and solid edge lines on the road are generated entirely via math in the fragment shader using UV coordinates—no image textures required!
* **Collision & Physics:** Features Axis-Aligned Bounding Box (AABB) collision detection. Hitting a wall or a building triggers a "CRASHED!" game-over state.
* **Director Cameras:** 6 unique camera angles, including follow-cams, spectator views, and an ImGui-powered custom free-cam.
* **Day/Night Mode:** Both Day and Night Modes are supported with appropriate lighting and surroundings.
---

## Control Guide

### **Vehicle Controls**
| Key | Action |
| :--- | :--- |
| **W** | Accelerate forward |
| **S** | Reverse / Brake |
| **A** | Steer Left |
| **D** | Steer Right |
| **H** | Headlights Toggle |
| **SPACE** | **Reset Car** (Use this to restart the game if you crash into a wall) |

### **Environment Controls**
| Key | Action |
| :--- | :--- |
| **UP Arrow** | Increase building fan rotation speed |
| **DOWN Arrow** | Decrease building fan rotation speed |
| **LEFT Arrow** | Pan Camera Left (Only works in **Ground Cam** mode) |
| **RIGHT Arrow**| Pan Camera Right (Only works in **Ground Cam** mode) |
| **N** | Day/Night toggle |
| **B** | Select next building in Ground or Light Cam |

---

## Camera Modes (Press 0 - 5)

Press the number keys to seamlessly switch between different cinematic views:

* **`0` - Sky Cam:** A high-altitude, top-down view of the entire track.
* **`1` - Car Cam:** A classic 3rd-person chase camera mounted right behind the car.
* **`2` - Ground Cam:** A spectator view from the base of the selected building. (Use `Left/Right` arrows to pan your head).
* **`3` - Light Cam:** A dynamic, swinging camera mounted to the streetlamp of the selected building.
* **`4` - Heli Cam:** A high-angle helicopter chase camera tracking the car from above.
* **`5` - Custom Cam (Default):** A static camera that you can manually position using the **ImGui "Camera Director" window** on your screen.

---

## Directions to run
Inside the root directory,

1) Compile: `make`
2) Run: `./game`
