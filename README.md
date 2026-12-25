# Syeagine

Syeagine is a modular 3D rendering engine project written in C++20.
The current example opens a GLFW window and renders an OpenGL triangle.

## Requirements

- C++20 compiler
- CMake 3.20 or newer
- Ninja
- GLFW 3
- GLM
- spdlog
- Dear ImGui

On Ubuntu, install the initial development dependencies with:

```bash
sudo apt update
sudo apt install build-essential cmake ninja-build clang-format \
  libglfw3-dev libglm-dev libspdlog-dev libimgui-dev pkg-config
```

## Configure and build

```bash
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Debug
cmake --build build
```

## Run

The core sandbox starts and prints the engine version:

```bash
./build/syeagine_sandbox
```

The standalone triangle example opens a window and renders with OpenGL:

```bash
./build/syeagine_triangle
```

The 3D scene example renders a cube, sphere, pyramid, and plane with a free camera:

```bash
./build/syeagine_scene3d
```

Controls: **WASD** to move, **mouse** to look, **Space/Shift** to move vertically,
and **Escape** to close the window.

The example selects its backend through `syeagine::rhi::createRenderDevice`. The
`Null` backend can be selected without a window or GPU and is covered by the RHI
factory test.

## Test

```bash
ctest --test-dir build --output-on-failure
```
