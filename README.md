# Blockheads Clone
This Project is me just vibe-coding an old game called Blockheads that I used to play when I was in middle school. No copyright infringement intended; the goal is a faithful 1:1 desktop recreation of *The Blockheads* in C++20 and OpenGL.

Credits to [Dave Frampton](https://bsky.app/profile/majicdave.bsky.social) as the original creator of Blockheads.

## Design & Roadmap

The project targets full gameplay parity with *The Blockheads* (2.5D cylindrical wrap-around world, multi-Blockhead action queuing, survival & temperature simulation, multi-tier crafting & electricity, dynamic fluids/lighting, and flora/fauna ecosystems), adapted for mouse/keyboard and offline-first play:

- **[Game Design Specification](docs/GAME_DESIGN.md):** Detailed 1:1 mechanics reference (world sizes & strata, 2.5D depth layers, lighting, Blockhead AI, crafting tree, flora/fauna, UI, and desktop controls).
- **[Implementation Roadmap](docs/ROADMAP.md):** Modular C++20 architecture and phased milestones from the current OpenGL scaffold to full parity.

## Development

The C++ entry point is `src/main.cpp`. The current source tree separates game
startup, rendering, shaders, world data, and worker state into focused modules.
GLFW opens an 800×600 OpenGL 3.3 Core window using GLEW and GLM to render a
rotating placeholder block.

Install the system dependencies first. On Ubuntu or Debian:

```sh
sudo apt install build-essential cmake libglfw3-dev libglew-dev libglm-dev libgl1-mesa-dev
```

Then build with CMake. The first configure fetches Assimp; GLFW, GLEW, and GLM
are provided by the system packages:

```sh
cmake -S . -B build
cmake --build build
./build/blockheads
```

On Windows with MSYS2 UCRT64:

```sh
pacman -S --noconfirm --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-glfw mingw-w64-ucrt-x86_64-glew mingw-w64-ucrt-x86_64-glm mingw-w64-ucrt-x86_64-assimp
```

```powershell
cmake -S . -B build -G Ninja -DCMAKE_CXX_COMPILER=C:/msys64/ucrt64/bin/g++.exe -DCMAKE_PREFIX_PATH=C:/msys64/ucrt64 -DFETCHCONTENT_TRY_FIND_PACKAGE_MODE=ALWAYS
cmake --build build
.\build\blockheads.exe
```
