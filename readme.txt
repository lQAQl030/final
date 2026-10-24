# Earth, Moon and Sun — Real-Time Rendering with OpenGL / GLSL

![C++](https://img.shields.io/badge/C%2B%2B-Visual%20Studio%202022-blue)
![OpenGL](https://img.shields.io/badge/OpenGL-4.6%20%2F%20GLSL-green)

A real-time 3D scene of the Earth, the Moon and the Sun rendered with modern OpenGL and **GLSL shaders**. The Earth is shaded with diffuse and specular lighting and an animated cloud layer, the Sun orbits the Earth and acts as the light source, and the Moon orbits close by. The scene can be explored with a free-fly camera.

Final project for a Computer Graphics course (2023).

---

## Features

- **Procedural sphere mesh** — generated on the CPU from spherical coordinates with per-vertex normals and UVs, uploaded once as a VBO/EBO/VAO and reused for all three bodies
- **Animated orbits** — the Sun orbits the Earth (radius 20) and the Moon orbits at a smaller radius (3) and a higher speed, scaled down to 0.3×; positions are computed from `glfwGetTime()` every frame
- **Moving light source** — a directional light whose direction is updated from the Sun's position every frame, so the lit side of the Earth follows the Sun
- **Animated clouds** — a second texture (cloud map) is sampled with a time-based UV offset, so the clouds drift over the Earth's surface
- **Emissive Sun** — the Sun is drawn with its texture color only, without lighting, so it appears to glow
- **Free-fly camera** with keyboard movement and mouse-look

## Controls

| Input | Action |
| --- | --- |
| `W` / `S` | Move forward / backward |
| `A` / `D` | Move left / right |
| Hold left mouse button + drag | Rotate the camera (the cursor is hidden while held) |

---

## How It Works

### Rendering pipeline

`Source.cpp` creates a 1600 × 900 GLFW window, initializes GLEW, compiles and links the shader program from `shaders/`, and loads the textures with stb_image (mipmapped, linear filtering, repeat wrapping). Each frame it draws the shared sphere VAO three times — Earth, Sun and Moon — with its own model matrix, textures and light intensity. Depth testing and back-face culling are enabled.

### Shaders

- **Vertex shader** (`triangle_vertex.glsl`) — transforms positions by the model-view-projection matrix and normals by the normal matrix (inverse transpose of the model-view matrix), and passes the color and UV to the fragment shader.
- **Fragment shader** (`triangle_fragment.glsl`) — computes lighting in view space:
  - **Lambertian diffuse:** `max(dot(N, L), 0)`
  - **Phong specular:** `pow(max(dot(R, -V), 0), 55)` with the reflected light vector `R = reflect(-L, N)` and a fixed view direction
  - **Color:** `(surface texture + cloud texture) × light intensity × diffuse + specular`
  - When the light intensity is exactly `1.0` (used for the Sun), lighting is skipped and the texture color is output directly as a glow.

### Textures

| File | Used for |
| --- | --- |
| `earth_2k.jpg` | Earth surface color |
| `earth_clouds_2k.jpg` | Scrolling cloud layer |
| `sun_2k.jpg` | Sun surface (emissive) |
| `moon_2k.jpg` | Moon surface |

`moon_1k.jpg`, `moon_2k_hori.jpg` and `sun.jpg` are included but not loaded by the program.

---

## Getting Started

**Requirements:** Windows, Visual Studio 2022 (platform toolset v143) with the *Desktop development with C++* workload, and a GPU/driver that supports OpenGL 4.6 (the shaders use `#version 460 core`).

1. Clone the repository.
2. Open `GLSL_OceanWave.sln` in Visual Studio.
3. Select the **x64** platform (Debug or Release) and press **F5** to build and run.

Run the program from Visual Studio: shader and texture paths are relative (`../shaders/`, `../textures/`) to the project folder `GLSL_OceanWave/`, which also contains the required `glew32.dll` and `freeglut.dll`.

Third-party libraries are included in `Library/`, so no extra installation is required.

## Project Structure

```
2023_CG_Final/
├── GLSL_OceanWave.sln        # Visual Studio solution
├── GLSL_OceanWave/
│   ├── Source.cpp            # All C++ code: window, shaders, textures, sphere mesh, camera, render loop
│   └── *.dll / *.lib         # GLEW and freeglut binaries used at link / run time
├── shaders/
│   ├── triangle_vertex.glsl  # Vertex shader
│   └── triangle_fragment.glsl# Fragment shader (lighting, clouds, sun glow)
├── textures/                 # Earth, cloud, Moon and Sun texture maps
├── Library/                  # Third-party libraries (see below)
└── readme.txt                # Controls (in Chinese)
```

## Tech Stack

- **Language:** C++ (Visual Studio 2022), GLSL 4.60
- **Graphics API:** OpenGL 4.6 core profile shaders

### Third-party libraries (`Library/`)

| Library | Version | Used for |
| --- | --- | --- |
| [GLFW](https://www.glfw.org/) | 3.3.8 | Window, OpenGL context, keyboard and mouse input |
| [GLEW](https://glew.sourceforge.net/) | — | Loading OpenGL functions |
| [GLM](https://github.com/g-truc/glm) | 0.9.9.8 | Vector / matrix math, camera and model transforms |
| [stb_image](https://github.com/nothings/stb) | 2.27 | Loading JPEG textures |
| [freeglut](https://freeglut.sourceforge.net/) | — | Headers included and library linked, but no GLUT functions are called |

---

## Author

**Ricky Chou** · [@RickyChou030](https://github.com/RickyChou030)
