# Aster Engine

Aster Engine is a modular 3D rendering engine project written in C++20.
The first milestone establishes a reproducible application and build setup.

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

```bash
./build/aster_sandbox
```
